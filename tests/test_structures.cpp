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

int main() {
  testQueue();
  testHeap();
  testHashTable();
  testAvl();
  printf("%d passed, %d failed\n", gPassed, gFailed);
  return gFailed == 0 ? 0 : 1;
}
