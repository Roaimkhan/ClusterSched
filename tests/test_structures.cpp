// test_structures.cpp - assert-style tests for every hand-written structure and
// every scenario from spec section 17. One PASS/FAIL line per check, final count,
// non-zero exit when anything fails. Run from the repository root.

#include <cstdio>
#include <cstring>
#include <cmath>

#include "../modules/Models.h"
#include "../modules/Queue.h"
#include "../modules/Heap.h"
#include "../modules/HashTable.h"
#include "../modules/AVLTree.h"
#include "../modules/Graph.h"
#include "../src/Scheduler.h"

static int gPassed = 0;
static int gFailed = 0;

// Prints one PASS/FAIL line and counts it. O(1).
static void check(bool ok, const char* name) {
  if (ok) {
    gPassed++;
    printf("PASS %s\n", name);
  } else {
    gFailed++;
    printf("FAIL %s\n", name);
  }
}

// Builds a zeroed Job with the given identity fields. O(1).
static Job makeJob(int id, int priority, int submitTick) {
  Job j;
  memset(&j, 0, sizeof(Job));
  j.id = id;
  j.priority = priority;
  j.effPriority = priority;
  j.submitTick = submitTick;
  j.startTick = -1;
  j.endTick = -1;
  j.nodeId = -1;
  j.readyTick = -1;
  return j;
}

// ---------------------------------------------------------------- Queue tests

static void testQueue() {
  printf("-- Queue --\n");
  Queue<int> q;
  check(q.isEmpty() && q.size() == 0, "queue starts empty");
  q.enqueue(10);
  q.enqueue(20);
  q.enqueue(30);
  check(q.size() == 3 && !q.isEmpty(), "queue size after 3 enqueues");
  int out = 0;
  bool okOrder = q.dequeue(out) && out == 10 && q.dequeue(out) && out == 20 &&
                 q.dequeue(out) && out == 30;
  check(okOrder, "queue FIFO order");
  check(!q.dequeue(out), "dequeue on empty returns false");
  q.enqueue(1);
  q.enqueue(2);
  check(q.at(0, out) && out == 1 && q.at(1, out) && out == 2, "queue at() returns elements");
  check(!q.at(2, out) && !q.at(-1, out), "queue at() rejects out-of-range");
  q.dequeue(out);
  q.dequeue(out);
  check(q.isEmpty() && q.size() == 0, "queue empty again after draining");
}

// ----------------------------------------------------------------- Heap tests

static void testHeap() {
  printf("-- Heap --\n");
  Job jobs[6];
  for (int i = 0; i < 6; i++) jobs[i] = makeJob(i + 1, 0, 0);
  jobs[0].effPriority = 3; jobs[0].submitTick = 5;
  jobs[1].effPriority = 5; jobs[1].submitTick = 2;
  jobs[2].effPriority = 5; jobs[2].submitTick = 2;   // same as job 1, higher id
  jobs[3].effPriority = 1; jobs[3].submitTick = 0;
  jobs[4].effPriority = 5; jobs[4].submitTick = 1;
  jobs[5].effPriority = 3; jobs[5].submitTick = 5;   // same as job 0, higher id

  JobHeap h(byPriority);
  check(h.size() == 0 && h.top() == nullptr, "empty heap top is nullptr");
  check(h.pop() == nullptr, "empty heap pop is nullptr");
  for (int i = 0; i < 6; i++) h.push(&jobs[i]);
  check(h.size() == 6, "heap size after 6 pushes");

  int expectPriority[] = {5, 2, 3, 1, 6, 4};  // eff5 (tick1 id5), eff5 (tick2 id2), eff5 (tick2 id3), eff3 id1, eff3 id6, eff1 id4
  bool orderOk = true;
  for (int i = 0; i < 6; i++) {
    Job* j = h.pop();
    if (j == nullptr || j->id != expectPriority[i]) orderOk = false;
  }
  check(orderOk, "heap pops in priority order with submit/id tie-breaks");
  check(h.size() == 0 && h.pop() == nullptr, "heap empty after draining");

  for (int i = 0; i < 6; i++) h.push(&jobs[i]);
  h.setOrder(byFcfs);
  int expectFcfs[] = {4, 5, 2, 3, 1, 6};  // submit ticks 0,1,2,2,5,5
  bool fcfsOk = true;
  for (int i = 0; i < 6; i++) {
    Job* j = h.pop();
    if (j == nullptr || j->id != expectFcfs[i]) fcfsOk = false;
  }
  check(fcfsOk, "setOrder(byFcfs) re-sorts the heap");

  // byEndTick / bySubmitTick comparators
  jobs[0].endTick = 7; jobs[1].endTick = 3; jobs[2].endTick = 3; jobs[3].endTick = 12;
  JobHeap endH(byEndTick);
  endH.push(&jobs[0]); endH.push(&jobs[1]); endH.push(&jobs[2]); endH.push(&jobs[3]);
  check(endH.pop()->id == 2 && endH.pop()->id == 3 && endH.pop()->id == 1 && endH.pop()->id == 4,
        "byEndTick pops earliest end, lower id first");

  JobHeap subH(bySubmitTick);
  for (int i = 0; i < 6; i++) subH.push(&jobs[i]);
  check(subH.top()->id == 4, "bySubmitTick pops earliest submit first");

  // rebuild + at() raw array order + copyFrom
  while (subH.size() > 0) subH.pop();
  for (int i = 0; i < 6; i++) subH.push(&jobs[i]);
  JobHeap copy(bySubmitTick);
  copy.copyFrom(subH);
  check(copy.size() == subH.size(), "copyFrom copies every pointer");
  bool rawOk = true;
  for (int i = 0; i < subH.size(); i++) {
    if (subH.at(i) != copy.at(i)) rawOk = false;
  }
  check(rawOk, "copyFrom deep-copies the raw array");
  subH.rebuild();
  bool heapOk = true;
  for (int i = 1; i < subH.size(); i++) {
    int parent = (i - 1) / 2;
    if (bySubmitTick(subH.at(i), subH.at(parent))) heapOk = false;
  }
  check(heapOk, "rebuild restores heap property over raw array");
}

// ------------------------------------------------------------ HashTable tests

static int gHashVisitCount = 0;
static void countVisit(Job*&, void*) { gHashVisitCount++; }

// Deletes a Job value reached through forEach (test cleanup). O(1).
static void deleteVisit(Job*& v, void*) {
  delete v;
  v = nullptr;
}

static void testHashTable() {
  printf("-- HashTable --\n");
  HashTable<Job*> t;
  Job a = makeJob(1, 1, 0);
  Job b = makeJob(2, 1, 0);
  check(t.put(1, &a) && t.put(2, &b), "hash put accepts new keys");
  check(!t.put(1, &b), "hash duplicate key put returns false");
  check(t.size() == 2, "hash size ignores duplicate");
  Job* out = nullptr;
  check(t.get(1, out) && out == &a, "hash get returns stored value");
  check(!t.get(99, out), "hash get misses absent key");
  check(t.contains(2) && !t.contains(7), "hash contains");

  // rehash: insert well past load factor 0.75, every key must survive
  HashTable<Job*> big(8);
  for (int i = 0; i < 200; i++) {
    Job* j = new Job;
    *j = makeJob(i, 1, 0);
    big.put(i, j);
  }
  bool allFound = true;
  for (int i = 0; i < 200; i++) {
    Job* got = nullptr;
    if (!big.get(i, got) || got->id != i) allFound = false;
  }
  check(big.size() == 200 && allFound, "hash rehash keeps all keys");
  gHashVisitCount = 0;
  big.forEach(countVisit, nullptr);
  check(gHashVisitCount == 200, "hash forEach visits every entry");
  big.forEach(deleteVisit, nullptr);
}

// ---------------------------------------------------------------- AVL tests

// Builds a Node with the given identity and free resources. O(1).
static Node makeNode(int id, int gpus, int memGB) {
  Node n;
  memset(&n, 0, sizeof(Node));
  n.id = id;
  snprintf(n.name, sizeof(n.name), "node-%d", id);
  n.totalGPUs = gpus;
  n.freeGPUs = gpus;
  n.totalMem = memGB;
  n.freeMem = memGB;
  return n;
}

static void testAvl() {
  printf("-- AVLTree --\n");
  AVLTree empty;
  Node* probe = nullptr;
  probe = empty.findBestFit(1, 1);
  check(probe == nullptr, "findBestFit on empty tree is nullptr");
  empty.remove(probe);  // removing nullptr-keyed search result must not crash (no-op)
  check(empty.collect(nullptr, 0) == 0, "collect on empty tree returns 0");

  // sorted inserts must stay balanced (a plain BST would reach height 100)
  static Node sorted[100];
  AVLTree t;
  for (int i = 0; i < 100; i++) {
    sorted[i] = makeNode(i + 1, i + 1, 1024);
    t.insert(&sorted[i]);
  }
  Node* out[100];
  int total = t.collect(out, 100);
  bool inOrder = true;
  for (int i = 0; i < total; i++) {
    if (out[i]->id != i + 1) inOrder = false;
  }
  check(total == 100 && inOrder, "collect after sorted inserts is in-order by key");
  check(t.height() <= 12, "AVL stays balanced after 100 sorted inserts");

  // best-fit over the standard three-node cluster
  Node n1 = makeNode(1, 8, 256);
  Node n2 = makeNode(2, 4, 128);
  Node n3 = makeNode(3, 2, 64);
  AVLTree cluster;
  cluster.insert(&n1);
  cluster.insert(&n2);
  cluster.insert(&n3);
  check(cluster.findBestFit(1, 10) == &n3, "best fit picks smallest GPU node");
  check(cluster.findBestFit(4, 200) == &n1, "best fit skips nodes short on memory");
  check(cluster.findBestFit(4, 10) == &n2, "best fit picks exact GPU match");
  check(cluster.findBestFit(16, 10) == nullptr, "best fit nullptr when no GPU fits");
  check(cluster.findBestFit(2, 500) == nullptr, "best fit nullptr when no memory fits");

  // scheduler pattern: remove before freeGPUs changes, then reinsert
  cluster.remove(&n3);
  n3.freeGPUs -= 1;   // now 1 free GPU
  n3.freeMem -= 10;   // now 54 free mem
  cluster.insert(&n3);
  check(cluster.findBestFit(2, 10) == &n2, "node with 1 free GPU no longer fits 2-GPU jobs");
  check(cluster.findBestFit(1, 50) == &n3, "node still findable after key change");
  check(cluster.findBestFit(1, 55) == &n2, "best fit walks past a node short on memory");

  // deletes: remove leaf, root, and drain the big sorted tree
  cluster.remove(&n2);
  cluster.remove(&n1);
  cluster.remove(&n3);
  check(cluster.collect(out, 100) == 0 && cluster.height() == 0, "tree empty after deleting all");
  AVLTree drain;
  for (int i = 0; i < 100; i++) drain.insert(&sorted[i]);
  for (int i = 0; i < 100; i++) drain.remove(&sorted[i]);
  check(drain.collect(out, 100) == 0 && drain.height() == 0, "draining 100 sorted nodes keeps tree valid");
  drain.remove(&sorted[0]);  // removing an absent node is a safe no-op
  check(true, "remove of absent key is a safe no-op");
  drain.clear();
  check(drain.collect(out, 100) == 0, "clear empties the tree");
}

// --------------------------------------------------------------- Graph tests

static void testGraph() {
  printf("-- Graph --\n");
  Graph g;
  g.addEdge(1, 2);
  g.addEdge(2, 3);
  g.addEdge(1, 3);
  Graph::Edge* e = g.children(1);
  check(e != nullptr && e->child == 2 && e->next != nullptr && e->next->child == 3,
        "graph keeps children in insertion order");
  check(g.children(99) == nullptr, "graph children of unknown parent is nullptr");

  Job j1 = makeJob(1, 1, 0);
  Job j2 = makeJob(2, 1, 0);
  Job j3 = makeJob(3, 1, 0);
  Job j4 = makeJob(4, 1, 0);
  HashTable<Job*> jobs;
  jobs.put(1, &j1);
  jobs.put(2, &j2);
  jobs.put(3, &j3);
  jobs.put(4, &j4);

  // DAG: 1 -> 2 -> 3, 1 -> 3, isolated 4
  j1.indegree = 0; j2.indegree = 1; j3.indegree = 2; j4.indegree = 0;
  Graph dag;
  dag.addEdge(1, 2);
  dag.addEdge(1, 3);
  dag.addEdge(2, 3);
  int processed = dag.kahnPass(jobs);
  check(processed == 4, "kahn processes every job of a DAG");
  check(j1.kahnIn == 0 && j2.kahnIn == 0 && j3.kahnIn == 0 && j4.kahnIn == 0,
        "kahnIn is zero for all jobs after a DAG pass");

  // cycle 1 <-> 2, job 4 hangs behind job 1, job 3 isolated
  j1.indegree = 1; j2.indegree = 1; j3.indegree = 0; j4.indegree = 1;
  Graph cyc;
  cyc.addEdge(1, 2);
  cyc.addEdge(2, 1);
  cyc.addEdge(1, 4);
  processed = cyc.kahnPass(jobs);
  check(processed == 1, "kahn skips cycle members and counts the rest");
  check(j1.kahnIn > 0 && j2.kahnIn > 0, "cycle jobs left with kahnIn > 0");
  check(j4.kahnIn > 0, "job behind a cycle left with kahnIn > 0");
  check(j3.kahnIn == 0, "isolated job processed by kahn");

  cyc.clear();
  check(cyc.children(1) == nullptr, "clear empties every edge list");
}

// -------------------------------------------------------- scenario tests (17)

// Runs the scheduler until finished, with a safety cap. O(ticks * k log n).
static void runToFinish(Scheduler& s) {
  int guard = 0;
  while (!s.isFinished() && guard < 100000) {
    s.step();
    guard++;
  }
}

// Finds a job by id inside the completed log. O(n).
static Job* completedById(const Scheduler& s, int id) {
  const Queue<Job*>& log = s.completedLog();
  for (int i = 0; i < log.size(); i++) {
    Job* j = nullptr;
    if (log.at(i, j) && j->id == id) return j;
  }
  return nullptr;
}

// Writes a scratch input file for the error-handling tests. O(length).
static void writeTextFile(const char* path, const char* text) {
  FILE* f = fopen(path, "w");
  if (f == nullptr) return;
  fputs(text, f);
  fclose(f);
}

static void testScenarioSmall() {
  printf("-- scenario jobs_small (priority) --\n");
  Scheduler s;
  check(s.loadNodes("data/nodes.txt"), "load nodes.txt succeeds");
  check(s.loadJobs("data/jobs_small.txt"), "load jobs_small.txt succeeds");
  check(s.tick() == 0, "fresh scheduler is at tick 0");
  check(s.snapshotNodes(nullptr, 0) == 3, "three nodes loaded");
  check(s.snapshotPending(nullptr, 0) == 0, "nothing pending before the first tick");

  s.step();  // tick 0 -> schedules the four jobs that fit
  Job* run[64];
  int nRun = s.snapshotRunning(run, 64);
  check(nRun == 4, "four jobs running after tick 0");
  check(s.snapshotPending(run, 64) == 0, "nothing pending after tick 0 (job 4 not submitted yet)");
  s.step();  // tick 1 -> job 4 submits but cannot fit
  check(s.snapshotPending(run, 64) == 1, "job 4 pending after tick 1 (no fit yet)");
  runToFinish(s);

  Job* j1 = completedById(s, 1);
  Job* j2 = completedById(s, 2);
  Job* j3 = completedById(s, 3);
  Job* j4 = completedById(s, 4);
  Job* j5 = completedById(s, 5);
  check(j1 != nullptr && j1->nodeId == 1 && j1->startTick == 0 && j1->endTick == 3 &&
            j1->startTick - j1->submitTick == 0,
        "job 1 prep-data: node-1, ticks 0..3, wait 0");
  check(j2 != nullptr && j2->nodeId == 1 && j2->startTick == 0 && j2->endTick == 6 &&
            j2->startTick - j2->submitTick == 0,
        "job 2 train-big: node-1, ticks 0..6, wait 0");
  check(j3 != nullptr && j3->nodeId == 2 && j3->startTick == 0 && j3->endTick == 5 &&
            j3->startTick - j3->submitTick == 0,
        "job 3 train-mid: node-2, ticks 0..5, wait 0");
  check(j4 != nullptr && j4->nodeId == 3 && j4->startTick == 4 && j4->endTick == 6 &&
            j4->startTick - j4->submitTick == 3,
        "job 4 eval-quick: node-3, ticks 4..6, wait 3");
  check(j5 != nullptr && j5->nodeId == 3 && j5->startTick == 0 && j5->endTick == 4 &&
            j5->startTick - j5->submitTick == 0,
        "job 5 train-small: node-3, ticks 0..4, wait 0");
  Node* n1 = s.getNode(1);
  check(n1 != nullptr && strcmp(n1->name, "node-1") == 0, "node ids map to file order names");

  Job* j6 = s.getJob(6);
  check(j6 != nullptr && j6->status == REJECTED, "job 6 oversize is REJECTED");
  check(j6 != nullptr && strcmp(j6->reason, "exceeds every node") == 0,
        "job 6 reason is 'exceeds every node'");

  Metrics m = s.metrics();
  check(m.done == 5 && m.rejected == 1 && m.total == 6, "metrics: done 5, rejected 1, total 6");
  check(fabs(m.avgWait - 0.6) < 0.05, "average wait is 0.6");
  check(fabs(m.avgTurnaround - 4.6) < 0.05, "average turnaround is 4.6");
  check(m.makespan == 6, "makespan is 6");
  check(fabs(m.gpuUtilPct - 92.9) < 0.05, "GPU utilization is 92.9 percent");

  check(s.saveReport("/tmp/clustersched_report.txt", "/tmp/clustersched_report.csv"),
        "saveReport writes both files");
  FILE* rf = fopen("/tmp/clustersched_report.txt", "r");
  bool foundPolicy = false;
  bool foundMetrics = false;
  if (rf != nullptr) {
    char lineBuf[256];
    while (fgets(lineBuf, sizeof(lineBuf), rf) != nullptr) {
      if (strncmp(lineBuf, "Policy: priority", 16) == 0) foundPolicy = true;
      if (strncmp(lineBuf, "done=5 rejected=1 total=6", 25) == 0) foundMetrics = true;
    }
    fclose(rf);
  }
  check(foundPolicy && foundMetrics, "report.txt contains policy and metric summary");
  FILE* cf = fopen("/tmp/clustersched_report.csv", "r");
  bool foundHeader = false;
  if (cf != nullptr) {
    char lineBuf[256];
    if (fgets(lineBuf, sizeof(lineBuf), cf) != nullptr) {
      if (strncmp(lineBuf, "id,name,node,start,end,wait,status,reason", 41) == 0)
        foundHeader = true;
    }
    fclose(cf);
  }
  check(foundHeader, "report.csv starts with the header line");
}

static void testScenarioFcfs() {
  printf("-- scenario jobs_small (fcfs toggle) --\n");
  Scheduler s;
  s.loadNodes("data/nodes.txt");
  s.loadJobs("data/jobs_small.txt");
  s.setPolicy(POLICY_FCFS);
  check(s.getPolicy() == POLICY_FCFS, "setPolicy switches to FCFS");
  runToFinish(s);
  Job* j1 = completedById(s, 1);
  check(j1 != nullptr && j1->nodeId == 3, "FCFS puts job 1 on node-3 instead of node-1");
  Metrics m = s.metrics();
  check(m.done == 5 && fabs(m.avgWait - 0.6) < 0.05 && fabs(m.avgTurnaround - 4.6) < 0.05 &&
            m.makespan == 6 && fabs(m.gpuUtilPct - 92.9) < 0.05,
        "FCFS metrics are identical on jobs_small");
}

static void testScenarioDeps() {
  printf("-- scenario jobs_deps (dependency chain) --\n");
  Scheduler s;
  s.loadNodes("data/nodes.txt");
  check(s.loadJobs("data/jobs_deps.txt"), "load jobs_deps.txt succeeds");
  Job* wait[64];
  check(s.snapshotWaitingDeps(wait, 64) == 0, "nothing waiting before the first tick");
  s.step();
  check(s.snapshotWaitingDeps(wait, 64) == 2, "two jobs waiting on deps after tick 0");
  runToFinish(s);
  Job* j1 = completedById(s, 1);
  Job* j2 = completedById(s, 2);
  Job* j3 = completedById(s, 3);
  check(j1 != nullptr && j1->nodeId == 3 && j1->startTick == 0 && j1->endTick == 3,
        "prep runs on node-3 ticks 0..3");
  check(j2 != nullptr && j2->nodeId == 2 && j2->startTick == 3 && j2->endTick == 13,
        "train runs on node-2 ticks 3..13");
  check(j3 != nullptr && j3->nodeId == 3 && j3->startTick == 13 && j3->endTick == 17,
        "eval runs on node-3 ticks 13..17");
  Metrics m = s.metrics();
  check(m.done == 3 && m.rejected == 0, "deps: all three jobs done");
  check(fabs(m.avgWait - 5.33) < 0.05, "deps average wait is 5.33");
  check(fabs(m.avgTurnaround - 11.0) < 0.05, "deps average turnaround is 11.0");
  check(m.makespan == 17, "deps makespan is 17");
  check(fabs(m.gpuUtilPct - 18.5) < 0.05, "deps GPU utilization is 18.5 percent");
}

static void testScenarioCycle() {
  printf("-- scenario jobs_cycle (cycle detection) --\n");
  Scheduler s;
  s.loadNodes("data/nodes.txt");
  check(s.loadJobs("data/jobs_cycle.txt"), "load jobs_cycle.txt succeeds");
  Job* j1 = s.getJob(1);
  Job* j2 = s.getJob(2);
  check(j1 != nullptr && j1->status == REJECTED && strcmp(j1->reason, "dependency cycle") == 0,
        "job 1 rejected with reason 'dependency cycle'");
  check(j2 != nullptr && j2->status == REJECTED && strcmp(j2->reason, "dependency cycle") == 0,
        "job 2 rejected with reason 'dependency cycle'");
  runToFinish(s);
  Job* j3 = completedById(s, 3);
  check(j3 != nullptr && j3->nodeId == 3 && j3->startTick == 0 && j3->endTick == 2,
        "job 3 runs on node-3 ticks 0..2");
  Metrics m = s.metrics();
  check(m.done == 1 && m.rejected == 2, "cycle file: done 1, rejected 2");
}

static void testErrorHandling() {
  printf("-- error handling --\n");
  // malformed line (letters in a number field)
  writeTextFile("/tmp/clustersched_bad_line.txt",
                "# id name gpus memGB duration priority submitTick deps\n"
                "1 good-job 2 32 4 3 0 -\n"
                "2 bad-job x 32 4 3 0 -\n");
  Scheduler s1;
  s1.loadNodes("data/nodes.txt");
  bool loaded = s1.loadJobs("/tmp/clustersched_bad_line.txt");
  check(loaded && s1.metrics().total == 1, "malformed line is skipped, good line loads");
  check(s1.lastMessage[0] != '\0', "malformed line produces a lastMessage");

  // duplicate id
  writeTextFile("/tmp/clustersched_dup.txt",
                "1 first 2 32 4 3 0 -\n"
                "1 second 2 32 4 3 0 -\n");
  Scheduler s2;
  s2.loadNodes("data/nodes.txt");
  s2.loadJobs("/tmp/clustersched_dup.txt");
  check(s2.metrics().total == 1, "duplicate id line is skipped");
  check(s2.lastMessage[0] != '\0', "duplicate id produces a lastMessage");

  // missing file
  Scheduler s3;
  check(!s3.loadNodes("data/does_not_exist.txt"), "missing nodes file returns false");
  check(s3.lastMessage[0] != '\0', "missing nodes file produces a lastMessage");
  check(!s3.loadJobs("data/does_not_exist.txt"), "missing jobs file returns false");
  check(s3.lastMessage[0] != '\0', "missing jobs file produces a lastMessage");

  // unknown parent
  writeTextFile("/tmp/clustersched_orphan.txt",
                "1 orphan 2 32 4 3 0 99\n");
  Scheduler s4;
  s4.loadNodes("data/nodes.txt");
  s4.loadJobs("/tmp/clustersched_orphan.txt");
  Job* orphan = s4.getJob(1);
  check(orphan != nullptr && orphan->status == REJECTED &&
            strcmp(orphan->reason, "unknown parent") == 0,
        "job with unknown parent is REJECTED");
  check(s4.lastMessage[0] != '\0', "unknown parent produces a lastMessage");
}

static void testScenarioLarge() {
  printf("-- scenario jobs_large (policy comparison) --\n");
  Scheduler p;
  check(p.loadNodes("data/nodes.txt"), "load nodes for jobs_large");
  check(p.loadJobs("data/jobs_large.txt"), "load jobs_large.txt succeeds");
  runToFinish(p);
  Metrics mp = p.metrics();
  check(mp.total == 40 && mp.done + mp.rejected == mp.total && mp.done > 0,
        "jobs_large runs all 40 jobs to completion");

  Scheduler f;
  f.loadNodes("data/nodes.txt");
  f.loadJobs("data/jobs_large.txt");
  f.setPolicy(POLICY_FCFS);
  runToFinish(f);
  Metrics mf = f.metrics();
  check(fabs(mp.avgWait - mf.avgWait) > 0.01,
        "FCFS and Priority give different average waits on jobs_large");
  printf("INFO priority avgWait=%.2f avgTurnaround=%.2f util=%.1f%%\n", mp.avgWait,
         mp.avgTurnaround, mp.gpuUtilPct);
  printf("INFO fcfs avgWait=%.2f avgTurnaround=%.2f util=%.1f%%\n", mf.avgWait, mf.avgTurnaround,
         mf.gpuUtilPct);
}

int main() {
  testQueue();
  testHeap();
  testHashTable();
  testAvl();
  testGraph();
  testScenarioSmall();
  testScenarioFcfs();
  testScenarioDeps();
  testScenarioCycle();
  testErrorHandling();
  testScenarioLarge();
  printf("%d passed, %d failed\n", gPassed, gFailed);
  return gFailed == 0 ? 0 : 1;
}
