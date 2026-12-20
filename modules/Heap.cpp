#include "Heap.h"

bool byPriority(const Job* a, const Job* b) {
  if (a->effPriority != b->effPriority) return a->effPriority > b->effPriority;
  if (a->submitTick != b->submitTick) return a->submitTick < b->submitTick;
  return a->id < b->id;
}

bool byFcfs(const Job* a, const Job* b) {
  if (a->submitTick != b->submitTick) return a->submitTick < b->submitTick;
  return a->id < b->id;
}

bool byEndTick(const Job* a, const Job* b) {
  if (a->endTick != b->endTick) return a->endTick < b->endTick;
  return a->id < b->id;
}

bool bySubmitTick(const Job* a, const Job* b) {
  if (a->submitTick != b->submitTick) return a->submitTick < b->submitTick;
  return a->id < b->id;
}

JobHeap::JobHeap(JobBefore cmp) {
  cap = 8;
  n = 0;
  arr = new Job*[cap];
  before = cmp;
}

JobHeap::~JobHeap() {
  delete[] arr;
}

// Swaps two slots of the raw array. O(1).
static void swapJobs(Job** arr, int i, int j) {
  Job* tmp = arr[i];
  arr[i] = arr[j];
  arr[j] = tmp;
}

void JobHeap::push(Job* j) {
  if (n == cap) {  // doubles cap with new[] and copy when full
    int newCap = cap * 2;
    Job** bigger = new Job*[newCap];
    for (int i = 0; i < n; i++) bigger[i] = arr[i];
    delete[] arr;
    arr = bigger;
    cap = newCap;
  }
  arr[n] = j;
  n++;
  bubbleUp(n - 1);
}

Job* JobHeap::pop() {
  if (n == 0) return nullptr;
  Job* best = arr[0];
  n--;
  if (n > 0) {
    arr[0] = arr[n];
    bubbleDown(0);
  }
  return best;
}

Job* JobHeap::top() const {
  if (n == 0) return nullptr;
  return arr[0];
}

int JobHeap::size() const { return n; }

Job* JobHeap::at(int i) const {
  if (i < 0 || i >= n) return nullptr;
  return arr[i];
}

void JobHeap::setOrder(JobBefore cmp) {
  before = cmp;
  rebuild();
}

void JobHeap::rebuild() {
  for (int i = n / 2 - 1; i >= 0; i--) bubbleDown(i);
}

void JobHeap::copyFrom(const JobHeap& o) {
  if (this == &o) return;
  delete[] arr;
  cap = o.n > 0 ? o.n : 1;
  arr = new Job*[cap];
  n = o.n;
  for (int i = 0; i < n; i++) arr[i] = o.arr[i];
}

void JobHeap::bubbleUp(int i) {
  while (i > 0) {
    int parent = (i - 1) / 2;
    if (!before(arr[i], arr[parent])) break;
    swapJobs(arr, i, parent);
    i = parent;
  }
}

void JobHeap::bubbleDown(int i) {
  for (;;) {
    int left = 2 * i + 1;
    int right = 2 * i + 2;
    int best = i;
    if (left < n && before(arr[left], arr[best])) best = left;
    if (right < n && before(arr[right], arr[best])) best = right;
    if (best == i) break;
    swapJobs(arr, i, best);
    i = best;
  }
}
