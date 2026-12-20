#pragma once

#include "Models.h"

typedef bool (*JobBefore)(const Job* a, const Job* b);

bool byPriority(const Job* a, const Job* b);
bool byFcfs(const Job* a, const Job* b);
bool byEndTick(const Job* a, const Job* b);
bool bySubmitTick(const Job* a, const Job* b);

class JobHeap {
public:
  JobHeap(JobBefore cmp);
  ~JobHeap();
  void push(Job* j);
  Job* pop();
  Job* top() const;
  int size() const;
  Job* at(int i) const;
  void setOrder(JobBefore cmp);
  void rebuild();
  void copyFrom(const JobHeap& o);

private:
  Job** arr;
  int n, cap;
  JobBefore before;
  void bubbleUp(int i);
  void bubbleDown(int i);
};
