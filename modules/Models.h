#pragma once

enum Policy { POLICY_PRIORITY, POLICY_FCFS };

enum Status { NOT_SUBMITTED, WAITING_DEPS, PENDING, RUNNING, DONE, REJECTED };

struct Job {
  int id;
  char name[32];
  int gpus, memGB, duration, priority;
  int submitTick;
  int readyTick;
  int startTick, endTick, nodeId;
  int indegree;
  int kahnIn;
  int effPriority;
  Status status;
  char reason[48];
};

struct Node {
  int id;
  char name[32];
  int totalGPUs, freeGPUs, totalMem, freeMem;
};
