#include "Graph.h"

#include "Queue.h"

Graph::Graph() {}

Graph::~Graph() { clear(); }

void Graph::addEdge(int parentId, int childId) {
  Edge* head = nullptr;
  if (!adj.get(parentId, head)) {
    head = nullptr;
  }
  Edge* fresh = new Edge;
  fresh->child = childId;
  fresh->next = nullptr;
  if (head == nullptr) {
    adj.put(parentId, fresh);
    return;
  }
  // Append so the table's stored head pointer never has to be replaced.
  Edge* cur = head;
  while (cur->next != nullptr) cur = cur->next;
  cur->next = fresh;
}

Graph::Edge* Graph::children(int parentId) const {
  Edge* head = nullptr;
  adj.get(parentId, head);
  return head;
}

void Graph::freeEdges(Edge*& e, void*) {
  Edge* cur = e;
  while (cur != nullptr) {
    Edge* next = cur->next;
    delete cur;
    cur = next;
  }
  e = nullptr;
}

void Graph::initJob(Job*& j, void* ctx) {
  j->kahnIn = j->indegree;
  if (j->kahnIn == 0) {
    static_cast<Queue<Job*>*>(ctx)->enqueue(j);
  }
}

int Graph::kahnPass(HashTable<Job*>& jobs) {
  Queue<Job*> work;
  jobs.forEach(initJob, &work);
  int processed = 0;
  Job* j = nullptr;
  while (work.dequeue(j)) {
    processed++;
    for (Edge* e = children(j->id); e != nullptr; e = e->next) {
      Job* child = nullptr;
      if (jobs.get(e->child, child)) {
        child->kahnIn--;
        if (child->kahnIn == 0) work.enqueue(child);
      }
    }
  }
  return processed;
}

void Graph::clear() {
  adj.forEach(freeEdges, nullptr);
  adj.clear();
}
