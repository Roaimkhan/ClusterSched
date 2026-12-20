#include "Scheduler.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../modules/FileIO.h"

// ---- file-scope contexts for forEach callbacks -----------------------------

struct NodeMaxCtx { int maxG; int maxM; };
struct CapacityCtx { Scheduler* s; int maxG; int maxM; };
struct CycleCtx { Scheduler* s; bool found; };
struct PropagateCtx { Scheduler* s; bool* changed; };
struct WaitCtx { Job** out; int maxN; int count; int total; };
struct MetricCtx { double waitSum, turnSum, gpuTicks; int done, rejected, makespan; };
struct RowCtx { Job** rows; int count; };
struct DepLine { int childId; char text[128]; };

// ---- construction / destruction -------------------------------------------

Scheduler::Scheduler()
    : submitHeap(bySubmitTick),
      pendingHeap(byPriority),
      runningHeap(byEndTick),
      policy(POLICY_PRIORITY),
      aging(false),
      now(0),
      totalGPUs(0) {
  lastMessage[0] = '\0';
}

Scheduler::~Scheduler() {
  jobs.forEach(cbDeleteJob, nullptr);
  nodes.forEach(cbDeleteNode, nullptr);
}

// ---- small helpers ---------------------------------------------------------

void Scheduler::rejectJob(Job* j, const char* why) {
  j->status = REJECTED;
  snprintf(j->reason, sizeof(j->reason), "%s", why);
  snprintf(lastMessage, sizeof(lastMessage), "job %d rejected: %s", j->id, why);
}

void Scheduler::makePending(Job* j) {
  j->status = PENDING;
  j->readyTick = now;
  j->effPriority = j->priority;
  pendingHeap.push(j);
}

Job* Scheduler::jobById(int id) const {
  Job* j = nullptr;
  jobs.get(id, j);
  return j;
}

Node* Scheduler::nodeById(int id) const {
  Node* n = nullptr;
  nodes.get(id, n);
  return n;
}

void Scheduler::largestNode(int* outGPUs, int* outMem) const {
  NodeMaxCtx c;
  c.maxG = 0;
  c.maxM = 0;
  nodes.forEach(cbMaxNode, &c);
  *outGPUs = c.maxG;
  *outMem = c.maxM;
}

Job* Scheduler::getJob(int id) const { return jobById(id); }

Node* Scheduler::getNode(int id) const { return nodeById(id); }

// ---- static forEach callbacks ----------------------------------------------

void Scheduler::cbDeleteJob(Job*& j, void*) {
  delete j;
  j = nullptr;
}

void Scheduler::cbDeleteNode(Node*& n, void*) {
  delete n;
  n = nullptr;
}

void Scheduler::cbMaxNode(Node* const& n, void* ctx) {
  NodeMaxCtx* c = static_cast<NodeMaxCtx*>(ctx);
  if (n->totalGPUs > c->maxG) c->maxG = n->totalGPUs;
  if (n->totalMem > c->maxM) c->maxM = n->totalMem;
}

void Scheduler::cbCapacity(Job*& j, void* ctx) {
  CapacityCtx* c = static_cast<CapacityCtx*>(ctx);
  if (j->status == REJECTED) return;
  if (j->gpus > c->maxG || j->memGB > c->maxM) c->s->rejectJob(j, "exceeds every node");
}

void Scheduler::cbRejectCycle(Job*& j, void* ctx) {
  CycleCtx* c = static_cast<CycleCtx*>(ctx);
  if (j->kahnIn > 0 && j->status != REJECTED) {
    c->s->rejectJob(j, "dependency cycle");
    c->found = true;
  }
}

void Scheduler::cbPropagate(Job*& j, void* ctx) {
  PropagateCtx* p = static_cast<PropagateCtx*>(ctx);
  if (j->status != REJECTED) return;
  for (Graph::Edge* e = p->s->deps.children(j->id); e != nullptr; e = e->next) {
    Job* child = p->s->jobById(e->child);
    if (child != nullptr && child->status != REJECTED) {
      p->s->rejectJob(child, "parent rejected");
      *p->changed = true;
    }
  }
}

void Scheduler::cbPushSubmit(Job*& j, void* ctx) {
  if (j->status == REJECTED) return;
  j->status = NOT_SUBMITTED;
  static_cast<JobHeap*>(ctx)->push(j);
}

void Scheduler::cbCollectWaiting(Job* const& j, void* ctx) {
  WaitCtx* w = static_cast<WaitCtx*>(ctx);
  if (j->status != WAITING_DEPS) return;
  if (w->count < w->maxN) {
    w->out[w->count] = const_cast<Job*>(j);
    w->count++;
  }
  w->total++;
}

void Scheduler::cbAccumMetrics(Job* const& j, void* ctx) {
  MetricCtx* m = static_cast<MetricCtx*>(ctx);
  if (j->status == REJECTED) m->rejected++;
  if (j->status != DONE) return;
  m->done++;
  m->waitSum += j->startTick - j->submitTick;
  m->turnSum += j->endTick - j->submitTick;
  m->gpuTicks += static_cast<double>(j->gpus) * j->duration;
  if (j->endTick > m->makespan) m->makespan = j->endTick;
}

void Scheduler::cbCollectRows(Job* const& j, void* ctx) {
  RowCtx* r = static_cast<RowCtx*>(ctx);
  r->rows[r->count] = const_cast<Job*>(j);
  r->count++;
}

// ---- loading ---------------------------------------------------------------

bool Scheduler::loadNodes(const char* path) {
  lastMessage[0] = '\0';
  FILE* f = fopen(path, "r");
  if (f == nullptr) {
    snprintf(lastMessage, sizeof(lastMessage), "cannot open %s", path);
    return false;
  }
  char line[256];
  int nextId = 1;
  while (fileNextDataLine(f, line, sizeof(line))) {
    Node* n = new Node;
    if (!fileParseNode(line, n)) {
      delete n;
      snprintf(lastMessage, sizeof(lastMessage), "bad node line: %.80s", line);
      continue;
    }
    n->id = nextId;
    nextId++;
    nodes.put(n->id, n);
    nodeTree.insert(n);
    totalGPUs += n->totalGPUs;
  }
  fclose(f);
  return true;
}

bool Scheduler::loadJobs(const char* path) {
  lastMessage[0] = '\0';
  FILE* f = fopen(path, "r");
  if (f == nullptr) {
    snprintf(lastMessage, sizeof(lastMessage), "cannot open %s", path);
    return false;
  }

  // Phase 1: parse every line; remember dependency text per child id.
  const int kMaxDeps = 1024;
  DepLine* depLines = new DepLine[kMaxDeps];
  int depCount = 0;
  char line[256];
  while (fileNextDataLine(f, line, sizeof(line))) {
    Job* j = new Job;
    char deps[128];
    if (!fileParseJob(line, j, deps, sizeof(deps))) {
      delete j;
      snprintf(lastMessage, sizeof(lastMessage), "bad job line: %.80s", line);
      continue;
    }
    if (jobs.contains(j->id)) {
      delete j;
      snprintf(lastMessage, sizeof(lastMessage), "duplicate id in %.80s", path);
      continue;
    }
    jobs.put(j->id, j);
    if (!(deps[0] == '-' && deps[1] == '\0')) {
      if (depCount < kMaxDeps) {
        depLines[depCount].childId = j->id;
        snprintf(depLines[depCount].text, sizeof(depLines[depCount].text), "%s", deps);
        depCount++;
      } else {
        snprintf(lastMessage, sizeof(lastMessage), "too many dependency lines");
      }
    }
  }
  fclose(f);

  // Finalize step 1: resolve parents (unknown parent -> reject; else edge + indegree).
  for (int i = 0; i < depCount; i++) {
    Job* child = jobById(depLines[i].childId);
    if (child == nullptr) continue;
    char* tok = strtok(depLines[i].text, ",");
    while (tok != nullptr) {
      int parentId = atoi(tok);
      Job* parent = jobById(parentId);
      if (parent == nullptr) {
        rejectJob(child, "unknown parent");
      } else {
        deps.addEdge(parentId, child->id);
        child->indegree++;
      }
      tok = strtok(nullptr, ",");
    }
  }
  delete[] depLines;

  // Finalize step 2: capacity check against the largest node.
  CapacityCtx cap;
  cap.s = this;
  largestNode(&cap.maxG, &cap.maxM);
  jobs.forEach(cbCapacity, &cap);

  // Finalize step 3: Kahn pass; anything left with kahnIn > 0 sits in a cycle.
  deps.kahnPass(jobs);
  CycleCtx cyc;
  cyc.s = this;
  cyc.found = false;
  jobs.forEach(cbRejectCycle, &cyc);
  if (cyc.found) snprintf(lastMessage, sizeof(lastMessage), "dependency cycle detected");

  // Finalize step 4: reject children of rejected jobs until nothing changes.
  bool changed = true;
  while (changed) {
    changed = false;
    PropagateCtx pc;
    pc.s = this;
    pc.changed = &changed;
    jobs.forEach(cbPropagate, &pc);
  }

  // Finalize step 5: every surviving job enters the submit heap.
  jobs.forEach(cbPushSubmit, &submitHeap);
  return true;
}

void Scheduler::addJob(const Job& j) {
  if (jobs.contains(j.id)) {
    snprintf(lastMessage, sizeof(lastMessage), "duplicate id %d", j.id);
    return;
  }
  Job* copy = new Job;
  *copy = j;
  copy->submitTick = now + 1;
  copy->readyTick = -1;
  copy->startTick = -1;
  copy->endTick = -1;
  copy->nodeId = -1;
  copy->indegree = 0;
  copy->kahnIn = 0;
  copy->effPriority = copy->priority;
  copy->status = NOT_SUBMITTED;
  copy->reason[0] = '\0';
  int maxG = 0;
  int maxM = 0;
  largestNode(&maxG, &maxM);
  if (copy->gpus > maxG || copy->memGB > maxM) {
    rejectJob(copy, "exceeds every node");
    jobs.put(copy->id, copy);
    return;
  }
  jobs.put(copy->id, copy);
  submitHeap.push(copy);
}

void Scheduler::reset() {
  jobs.forEach(cbDeleteJob, nullptr);
  jobs.clear();
  nodes.forEach(cbDeleteNode, nullptr);
  nodes.clear();
  nodeTree.clear();
  deps.clear();
  while (submitHeap.size() > 0) submitHeap.pop();
  while (pendingHeap.size() > 0) pendingHeap.pop();
  while (runningHeap.size() > 0) runningHeap.pop();
  Job* discarded = nullptr;
  while (completed.dequeue(discarded)) {}
  now = 0;
  totalGPUs = 0;
  lastMessage[0] = '\0';
}

// ---- simulation ------------------------------------------------------------

void Scheduler::step() {
  // 1. FINISH jobs whose endTick has arrived; release resources; wake children.
  while (runningHeap.size() > 0 && runningHeap.top()->endTick <= now) {
    Job* j = runningHeap.pop();
    Node* n = nodeById(j->nodeId);
    if (n != nullptr) {
      nodeTree.remove(n);
      n->freeGPUs += j->gpus;
      n->freeMem += j->memGB;
      nodeTree.insert(n);
    }
    j->status = DONE;
    completed.enqueue(j);
    for (Graph::Edge* e = deps.children(j->id); e != nullptr; e = e->next) {
      Job* child = jobById(e->child);
      if (child == nullptr) continue;
      child->indegree--;
      if (child->indegree == 0 && child->status == WAITING_DEPS) makePending(child);
    }
  }

  // 2. SUBMIT jobs whose submitTick has arrived.
  while (submitHeap.size() > 0 && submitHeap.top()->submitTick <= now) {
    Job* j = submitHeap.pop();
    if (j->indegree == 0) makePending(j);
    else j->status = WAITING_DEPS;
  }

  // 3. AGING: boost effective priority of jobs that have waited, then rebuild.
  if (aging && policy == POLICY_PRIORITY) {
    for (int i = 0; i < pendingHeap.size(); i++) {
      Job* j = pendingHeap.at(i);
      j->effPriority = j->priority + (now - j->readyTick) / 5;
    }
    pendingHeap.rebuild();
  }

  // 4. SCHEDULE: best-fit every pending job that fits; hold the rest for next tick.
  Queue<Job*> hold;
  while (pendingHeap.size() > 0) {
    Job* j = pendingHeap.pop();
    Node* n = nodeTree.findBestFit(j->gpus, j->memGB);
    if (n == nullptr) {
      hold.enqueue(j);
      continue;
    }
    nodeTree.remove(n);
    n->freeGPUs -= j->gpus;
    n->freeMem -= j->memGB;
    nodeTree.insert(n);
    j->status = RUNNING;
    j->nodeId = n->id;
    j->startTick = now;
    j->endTick = now + j->duration;
    runningHeap.push(j);
  }
  Job* h = nullptr;
  while (hold.dequeue(h)) pendingHeap.push(h);

  now++;
}

void Scheduler::setPolicy(Policy p) {
  policy = p;
  pendingHeap.setOrder(p == POLICY_PRIORITY ? byPriority : byFcfs);
}

Policy Scheduler::getPolicy() const { return policy; }

void Scheduler::setAging(bool on) { aging = on; }

bool Scheduler::isFinished() const {
  return submitHeap.size() == 0 && pendingHeap.size() == 0 && runningHeap.size() == 0;
}

int Scheduler::tick() const { return now; }

// ---- snapshots and metrics --------------------------------------------------

Metrics Scheduler::metrics() const {
  MetricCtx m;
  m.waitSum = 0;
  m.turnSum = 0;
  m.gpuTicks = 0;
  m.done = 0;
  m.rejected = 0;
  m.makespan = 0;
  jobs.forEach(cbAccumMetrics, &m);
  Metrics out;
  out.done = m.done;
  out.rejected = m.rejected;
  out.total = jobs.size();
  out.makespan = m.makespan;
  out.avgWait = m.done > 0 ? m.waitSum / m.done : 0.0;
  out.avgTurnaround = m.done > 0 ? m.turnSum / m.done : 0.0;
  out.gpuUtilPct = (m.makespan > 0 && totalGPUs > 0)
                       ? 100.0 * m.gpuTicks / (static_cast<double>(totalGPUs) * m.makespan)
                       : 0.0;
  return out;
}

int Scheduler::snapshotNodes(Node** out, int maxN) const { return nodeTree.collect(out, maxN); }

int Scheduler::snapshotPending(Job** out, int maxN) const {
  JobHeap copy(policy == POLICY_PRIORITY ? byPriority : byFcfs);
  copy.copyFrom(pendingHeap);
  int total = copy.size();
  int k = 0;
  Job* j = nullptr;
  while (k < maxN && (j = copy.pop()) != nullptr) {
    out[k] = j;
    k++;
  }
  return total;
}

int Scheduler::snapshotRunning(Job** out, int maxN) const {
  JobHeap copy(byEndTick);
  copy.copyFrom(runningHeap);
  int total = copy.size();
  int k = 0;
  Job* j = nullptr;
  while (k < maxN && (j = copy.pop()) != nullptr) {
    out[k] = j;
    k++;
  }
  return total;
}

int Scheduler::snapshotWaitingDeps(Job** out, int maxN) const {
  WaitCtx w;
  w.out = out;
  w.maxN = maxN;
  w.count = 0;
  w.total = 0;
  jobs.forEach(cbCollectWaiting, &w);
  return w.total;
}

const Queue<Job*>& Scheduler::completedLog() const { return completed; }

bool Scheduler::saveReport(const char* txtPath, const char* csvPath) const {
  int n = jobs.size();
  Job** rows = new Job*[n > 0 ? n : 1];
  RowCtx r;
  r.rows = rows;
  r.count = 0;
  jobs.forEach(cbCollectRows, &r);
  Metrics m = metrics();
  const char* policyName = (policy == POLICY_PRIORITY) ? "priority" : "fcfs";
  bool okTxt = fileWriteReportTxt(txtPath, policyName, m, rows, r.count, nodes);
  bool okCsv = fileWriteReportCsv(csvPath, rows, r.count, nodes);
  delete[] rows;
  return okTxt && okCsv;
}
