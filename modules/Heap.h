#pragma once

#include "Models.h"

// Heap.h - array-based binary heap of Job pointers, ordered by a comparator
// function pointer. The raw array lives inside this class (spec section 14).

typedef bool (*JobBefore)(const Job* a, const Job* b);  // true if a must leave the heap before b

// Priority order: higher effPriority, then earlier submitTick, then lower id. O(1).
bool byPriority(const Job* a, const Job* b);
// FCFS order: earlier submitTick, then lower id. O(1).
bool byFcfs(const Job* a, const Job* b);
// Finish order: earlier endTick, then lower id. O(1).
bool byEndTick(const Job* a, const Job* b);
// Submission order: earlier submitTick, then lower id. O(1).
bool bySubmitTick(const Job* a, const Job* b);

class JobHeap {
public:
  // Creates an empty heap ordered by cmp. O(1).
  JobHeap(JobBefore cmp);
  // Frees the internal pointer array (jobs are not owned). O(1).
  ~JobHeap();
  // Pushes j and bubbles it up; grows the array by doubling. O(log n).
  void push(Job* j);
  // Removes and returns the best job, or nullptr when empty. O(log n).
  Job* pop();
  // Returns the best job without removing it, or nullptr when empty. O(1).
  Job* top() const;
  // Number of jobs stored. O(1).
  int size() const;
  // Raw array slot i (level order), used by aging and display. O(1).
  Job* at(int i) const;
  // Swaps the comparator, then rebuilds heap order. O(n).
  void setOrder(JobBefore cmp);
  // Bottom-up heapify of the raw array. O(n).
  void rebuild();
  // Deep-copies o's pointer array into this heap; own comparator kept. O(n).
  void copyFrom(const JobHeap& o);

private:
  Job** arr;
  int n, cap;
  JobBefore before;
  // Restores order moving from slot i toward the root. O(log n).
  void bubbleUp(int i);
  // Restores order moving from slot i toward the leaves. O(log n).
  void bubbleDown(int i);
};
