#pragma once

// Queue.h - the one linear structure: singly linked FIFO queue (header-only template).

template <typename T>
class Queue {
public:
  // Creates an empty queue. O(1).
  Queue() : head(nullptr), tail(nullptr), count(0) {}

  // Frees every node; payloads are not owned. O(n).
  ~Queue() {
    while (head != nullptr) {
      QNode* tmp = head;
      head = head->next;
      delete tmp;
    }
  }

  // Appends v at the tail. O(1).
  void enqueue(const T& v) {
    QNode* q = new QNode;
    q->data = v;
    q->next = nullptr;
    if (tail != nullptr) tail->next = q;
    else head = q;
    tail = q;
    count++;
  }

  // Removes the head into out; false when empty. O(1).
  bool dequeue(T& out) {
    if (head == nullptr) return false;
    out = head->data;
    QNode* tmp = head;
    head = head->next;
    delete tmp;
    if (head == nullptr) tail = nullptr;
    count--;
    return true;
  }

  // True when there are no elements. O(1).
  bool isEmpty() const { return head == nullptr; }

  // Number of elements. O(1).
  int size() const { return count; }

  // Copies 0-based element i into out; false when i is out of range. O(i).
  bool at(int i, T& out) const {
    if (i < 0 || i >= count) return false;
    QNode* cur = head;
    for (int k = 0; k < i; k++) cur = cur->next;
    out = cur->data;
    return true;
  }

private:
  struct QNode { T data; QNode* next; };
  QNode* head;
  QNode* tail;
  int count;
};
