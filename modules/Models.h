#pragma once

// Models.h - shared Job / Node data model (spec section 4).

enum Policy { POLICY_PRIORITY, POLICY_FCFS };

enum Status { NOT_SUBMITTED, WAITING_DEPS, PENDING, RUNNING, DONE, REJECTED };

struct Job {
  int id;
  char name[32];
  int gpus, memGB, duration, priority;  // priority 1 (low) to 5 (high); duration >= 1 tick
  int submitTick;
  int readyTick;                        // tick it entered the pending heap, -1 until then
  int startTick, endTick, nodeId;       // -1 until set
  int indegree;                         // unfinished parents (dependency counter)
  int kahnIn;                           // scratch copy used only by the cycle check
  int effPriority;                      // priority plus aging bonus, used by the comparator
  Status status;
  char reason[48];                      // why REJECTED, empty otherwise
};

struct Node {
  int id;
  char name[32];
  int totalGPUs, freeGPUs, totalMem, freeMem;
};
