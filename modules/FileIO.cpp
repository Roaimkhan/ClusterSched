#include "FileIO.h"

#include <cstdlib>
#include <cstring>

bool fileNextDataLine(FILE* f, char* buf, int cap) {
  while (fgets(buf, cap, f) != nullptr) {
    size_t len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
      buf[--len] = '\0';
    }
    char* p = buf;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '\0' || *p == '#') continue;
    if (p != buf) memmove(buf, p, strlen(p) + 1);
    return true;
  }
  return false;
}

bool fileParseNode(const char* line, Node* out) {
  char name[32];
  int gpus = 0;
  int mem = 0;
  if (sscanf(line, "%31s %d %d", name, &gpus, &mem) != 3) return false;
  if (gpus <= 0 || mem <= 0) return false;
  snprintf(out->name, sizeof(out->name), "%s", name);
  out->id = 0;  // assigned by loadNodes in file order
  out->totalGPUs = gpus;
  out->freeGPUs = gpus;
  out->totalMem = mem;
  out->freeMem = mem;
  return true;
}

bool fileParseJob(const char* line, Job* out, char* depsOut, int depsCap) {
  char name[32];
  char deps[128];
  int id = 0, gpus = 0, mem = 0, dur = 0, pri = 0, sub = 0;
  int got = sscanf(line, "%d %31s %d %d %d %d %d %127s", &id, name, &gpus, &mem, &dur, &pri,
                   &sub, deps);
  if (got != 8) return false;
  if (id <= 0 || gpus < 0 || mem <= 0 || dur < 1 || pri < 1 || pri > 5 || sub < 0) return false;
  out->id = id;
  snprintf(out->name, sizeof(out->name), "%s", name);
  out->gpus = gpus;
  out->memGB = mem;
  out->duration = dur;
  out->priority = pri;
  out->submitTick = sub;
  out->readyTick = -1;
  out->startTick = -1;
  out->endTick = -1;
  out->nodeId = -1;
  out->indegree = 0;
  out->kahnIn = 0;
  out->effPriority = pri;
  out->status = NOT_SUBMITTED;
  out->reason[0] = '\0';
  snprintf(depsOut, depsCap, "%s", deps);
  return true;
}

// Status enum as the report's short string. O(1).
static const char* statusName(Status s) {
  switch (s) {
    case NOT_SUBMITTED: return "NOT_SUBMITTED";
    case WAITING_DEPS: return "WAITING_DEPS";
    case PENDING: return "PENDING";
    case RUNNING: return "RUNNING";
    case DONE: return "DONE";
    case REJECTED: return "REJECTED";
  }
  return "?";
}

// Sorts rows by job id (insertion sort; tables are small). O(n^2).
static void sortRowsById(Job** rows, int n) {
  for (int i = 1; i < n; i++) {
    Job* key = rows[i];
    int k = i - 1;
    while (k >= 0 && rows[k]->id > key->id) {
      rows[k + 1] = rows[k];
      k--;
    }
    rows[k + 1] = key;
  }
}

// Node display name for id, or "-". O(1) average.
static const char* nodeNameOf(const HashTable<Node*>& nodes, int nodeId) {
  if (nodeId < 0) return "-";
  Node* n = nullptr;
  if (nodes.get(nodeId, n)) return n->name;
  return "-";
}

bool fileWriteReportTxt(const char* path, const char* policyName, const Metrics& m,
                        Job** rows, int n, const HashTable<Node*>& nodes) {
  FILE* f = fopen(path, "w");
  if (f == nullptr) return false;
  sortRowsById(rows, n);
  fprintf(f, "ClusterSched report\n");
  fprintf(f, "Policy: %s\n", policyName);
  fprintf(f, "\n%-4s %-16s %-8s %6s %6s %6s %-14s %s\n", "ID", "Name", "Node", "Start", "End",
          "Wait", "Status", "Reason");
  for (int i = 0; i < n; i++) {
    Job* j = rows[i];
    int wait = (j->status == DONE) ? j->startTick - j->submitTick : -1;
    fprintf(f, "%-4d %-16s %-8s %6d %6d %6d %-14s %s\n", j->id, j->name,
            nodeNameOf(nodes, j->nodeId), j->startTick, j->endTick, wait, statusName(j->status),
            j->reason);
  }
  fprintf(f, "\nMetrics\n");
  fprintf(f, "done=%d rejected=%d total=%d\n", m.done, m.rejected, m.total);
  fprintf(f, "avgWait=%.2f avgTurnaround=%.2f makespan=%d gpuUtil=%.1f%%\n", m.avgWait,
          m.avgTurnaround, m.makespan, m.gpuUtilPct);
  fclose(f);
  return true;
}

bool fileWriteReportCsv(const char* path, Job** rows, int n, const HashTable<Node*>& nodes) {
  FILE* f = fopen(path, "w");
  if (f == nullptr) return false;
  sortRowsById(rows, n);
  fprintf(f, "id,name,node,start,end,wait,status,reason\n");
  for (int i = 0; i < n; i++) {
    Job* j = rows[i];
    int wait = (j->status == DONE) ? j->startTick - j->submitTick : -1;
    fprintf(f, "%d,%s,%s,%d,%d,%d,%s,%s\n", j->id, j->name, nodeNameOf(nodes, j->nodeId),
            j->startTick, j->endTick, wait, statusName(j->status), j->reason);
  }
  fclose(f);
  return true;
}
