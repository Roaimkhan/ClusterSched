#pragma once

#include "../modules/Models.h"
#include "../modules/Queue.h"
#include "../modules/Heap.h"
#include "../modules/HashTable.h"
#include "../modules/AVLTree.h"
#include "../modules/Graph.h"

// Scheduler.h - the only class the GUI talks to (spec section 14).

struct Metrics {
  double avgWait, avgTurnaround, gpuUtilPct;
  int makespan, done, rejected, total;
};

class Scheduler {
public:
  // Creates an empty scheduler at tick 0 (priority policy, aging off). O(1).
  Scheduler();
  // Deletes every Job and Node it owns. O(J + N).
  ~Scheduler();

  // Loads nodes from a text file; false when the file cannot be opened. O(N).
  bool loadNodes(const char* path);
  // Loads jobs, resolves dependencies, runs the cycle check and fills the
  // submit heap; false when the file cannot be opened. O(J log J + V + E).
  bool loadJobs(const char* path);
  // Copies one job for Add Random Job: submitTick becomes now + 1. O(log J).
  void addJob(const Job& j);
  // Frees everything and returns to tick 0 (policy and aging are kept). O(J + N).
  void reset();
  // One simulation tick: finish, submit, age, schedule (spec section 15). O(k log n).
  void step();
  // Switches the pending-heap order between priority and FCFS. O(n).
  void setPolicy(Policy p);
  // Current scheduling policy. O(1).
  Policy getPolicy() const;
  // Turns aging on or off; only applies while the policy is priority. O(1).
  void setAging(bool on);
  // True when the submit, pending and running heaps are all empty. O(1).
  bool isFinished() const;
  // Current tick number. O(1).
  int tick() const;
  // Computes metrics over DONE jobs. O(J).
  Metrics metrics() const;
  // In-order node copy (by freeGPUs); returns the total node count. O(N).
  int snapshotNodes(Node** out, int maxN) const;
  // Pending jobs in true order, via a heap copy; returns the total count. O(n log n).
  int snapshotPending(Job** out, int maxN) const;
  // Running jobs by finish time, via a heap copy; returns the total count. O(n log n).
  int snapshotRunning(Job** out, int maxN) const;
  // Jobs waiting on dependencies in hash order; returns the total count. O(J).
  int snapshotWaitingDeps(Job** out, int maxN) const;
  // FIFO log of finished jobs. O(1).
  const Queue<Job*>& completedLog() const;
  // Writes report.txt and report.csv; false when a file cannot be written. O(J log J).
  bool saveReport(const char* txtPath, const char* csvPath) const;
  // Looks a job up by id (used by tests to assert status and reasons). O(1) average.
  Job* getJob(int id) const;
  // Looks a node up by id (used by tests). O(1) average.
  Node* getNode(int id) const;

  // Last load error or warning, shown in the GUI status line.
  char lastMessage[128];

private:
  HashTable<Job*> jobs;
  HashTable<Node*> nodes;
  AVLTree nodeTree;
  Graph deps;
  JobHeap submitHeap;    // bySubmitTick
  JobHeap pendingHeap;   // byPriority or byFcfs
  JobHeap runningHeap;   // byEndTick
  Queue<Job*> completed;
  Policy policy;
  bool aging;
  int now;
  int totalGPUs;

  // Marks j REJECTED with reason why and records it in lastMessage. O(1).
  void rejectJob(Job* j, const char* why);
  // Status PENDING, readyTick = now, effPriority = priority, push pending. O(log n).
  void makePending(Job* j);
  // Job pointer for id, or nullptr. O(1) average.
  Job* jobById(int id) const;
  // Node pointer for id, or nullptr. O(1) average.
  Node* nodeById(int id) const;
  // Largest free capacity currently in the cluster (or 0 with no nodes). O(N).
  void largestNode(int* outGPUs, int* outMem) const;

  // forEach callbacks (static so they can reach private state).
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
