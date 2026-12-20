#pragma once

#include "HashTable.h"
#include "Models.h"

// Graph.h - directed dependency graph (parent to child) for job pipelines,
// with Kahn's topological pass for cycle detection (spec section 14).

class Graph {
public:
  struct Edge { int child; Edge* next; };

  // Creates an empty graph. O(1).
  Graph();
  // Frees every edge; payloads are not owned. O(V + E).
  ~Graph();

  // Adds a directed edge parentId -> childId. O(1).
  void addEdge(int parentId, int childId);
  // First edge of parentId's child list, or nullptr. O(1) average.
  Edge* children(int parentId) const;
  // Copies indegree into kahnIn and runs Kahn with a Queue; returns jobs
  // processed. Any job left with kahnIn > 0 is on or behind a cycle. O(V + E).
  int kahnPass(HashTable<Job*>& jobs);
  // Frees every edge and empties the table (used by Scheduler::reset). O(V + E).
  void clear();

private:
  HashTable<Edge*> adj;  // parent id -> first edge

  // Frees one parent's edge list (forEach helper). O(degree).
  static void freeEdges(Edge*& e, void* ctx);
  // Copies indegree to kahnIn and enqueues zero-indegree jobs. O(1) per job.
  static void initJob(Job*& j, void* ctx);
};
