#pragma once

template <typename T>
class Queue {
public:
  Queue() : head(nullptr), tail(nullptr), count(0) {}

  ~Queue() {
    while (head != nullptr) {
      QNode* tmp = head;
      head = head->next;
      delete tmp;
    }
  }

  void enqueue(const T& v) {
    QNode* q = new QNode;
    q->data = v;
    q->next = nullptr;
    if (tail != nullptr) tail->next = q;
    else head = q;
    tail = q;
    count++;
  }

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

  bool isEmpty() const { return head == nullptr; }

  int size() const { return count; }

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
