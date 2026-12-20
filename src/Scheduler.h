#pragma once

#include "../modules/Models.h"
#include "../modules/Queue.h"
#include "../modules/Heap.h"
#include "../modules/HashTable.h"
#include "../modules/AVLTree.h"
#include "../modules/Graph.h"

struct Metrics {
  double avgWait, avgTurnaround, gpuUtilPct;
  int makespan, done, rejected, total;
};

class Scheduler {
public:
  Scheduler();
  ~Scheduler();

  bool loadNodes(const char* path);
  bool loadJobs(const char* path);
  void addJob(const Job& j);
  void reset();
  void step();
  void setPolicy(Policy p);
  Policy getPolicy() const;
  void setAging(bool on);
  bool isFinished() const;
  int tick() const;
  Metrics metrics() const;
  int snapshotNodes(Node** out, int maxN) const;
  int snapshotPending(Job** out, int maxN) const;
  int snapshotRunning(Job** out, int maxN) const;
  int snapshotWaitingDeps(Job** out, int maxN) const;
  const Queue<Job*>& completedLog() const;
  bool saveReport(const char* txtPath, const char* csvPath) const;
  Job* getJob(int id) const;
  Node* getNode(int id) const;

  char lastMessage[128];

private:
  HashTable<Job*> jobs;
  HashTable<Node*> nodes;
  AVLTree nodeTree;
  Graph deps;
  JobHeap submitHeap;
  JobHeap pendingHeap;
  JobHeap runningHeap;
  Queue<Job*> completed;
  Policy policy;
  bool aging;
  int now;
  int totalGPUs;

  void rejectJob(Job* j, const char* why);
  void makePending(Job* j);
  Job* jobById(int id) const;
  Node* nodeById(int id) const;
  void largestNode(int* outGPUs, int* outMem) const;

  static void cbDeleteJob(Job*& j, void* ctx);
  static void cbDeleteNode(Node*& n, void* ctx);
  static void cbMaxNode(Node* const& n, void* ctx);
  static void cbCapacity(Job*& j, void* ctx);
  static void cbRejectCycle(Job*& j, void* ctx);
  static void cbPropagate(Job*& j, void* ctx);
  static void cbPushSubmit(Job*& j, void* ctx);
  static void cbCollectWaiting(Job* const& j, void* ctx);
  static void cbAccumMetrics(Job* const& j, void* ctx);
  static void cbCollectRows(Job* const& j, void* ctx);
};
