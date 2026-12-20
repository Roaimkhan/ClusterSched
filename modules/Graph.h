#pragma once

#include "HashTable.h"
#include "Models.h"

class Graph {
public:
  struct Edge { int child; Edge* next; };

  Graph();
  ~Graph();

  void addEdge(int parentId, int childId);
  Edge* children(int parentId) const;
  int kahnPass(HashTable<Job*>& jobs);
  void clear();

private:
  HashTable<Edge*> adj;

  static void freeEdges(Edge*& e, void* ctx);
  static void initJob(Job*& j, void* ctx);
};
