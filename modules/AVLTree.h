#pragma once

#include "Models.h"

// AVLTree.h - AVL tree of Node* ordered by the pair (freeGPUs, then id),
// used for best-fit node selection (spec section 14).

class AVLTree {
public:
  // Creates an empty tree. O(1).
  AVLTree();
  // Frees every AVL node; Node payloads are not owned. O(N).
  ~AVLTree();

  // Inserts n with single/double rotations to stay balanced. O(log N).
  void insert(Node* n);
  // Removes n's key from the tree; MUST be called before n->freeGPUs changes. O(log N).
  void remove(Node* n);
  // Smallest freeGPUs >= gpus whose freeMem >= memGB, else nullptr. O(log N) typical.
  Node* findBestFit(int gpus, int memGB) const;
  // In-order copy of up to maxN pointers; returns the total node count. O(N).
  int collect(Node** out, int maxN) const;
  // Frees every AVL node, leaving the tree empty (used by Scheduler::reset). O(N).
  void clear();
  // Height of the tree root; used by tests to verify balance. O(1).
  int height() const;

private:
  struct AvlNode { Node* node; int height; AvlNode* left; AvlNode* right; };
  AvlNode* root;

  // Key order: freeGPUs first, then id. O(1).
  static bool keyLess(const Node* a, const Node* b);
  // Height of r (0 for nullptr). O(1).
  static int heightOf(const AvlNode* r);
  // Recomputes r's height from its children. O(1).
  static void updateHeight(AvlNode* r);
  // Right rotation rooted at r. O(1).
  static AvlNode* rotateRight(AvlNode* r);
  // Left rotation rooted at r. O(1).
  static AvlNode* rotateLeft(AvlNode* r);
  // Rebalances r and returns the new subtree root. O(1).
  static AvlNode* rebalance(AvlNode* r);
  // Recursive insert with rebalancing. O(log N).
  static AvlNode* insertRec(AvlNode* r, Node* n);
  // Recursive delete with rebalancing. O(log N).
  static AvlNode* removeRec(AvlNode* r, Node* n);
  // Node with the smallest key in r's subtree. O(log N).
  static AvlNode* findMin(AvlNode* r);
  // Frees every AvlNode under r. O(N).
  static void freeRec(AvlNode* r);
  // In-order fill of out until maxN; counts every visited node. O(N).
  static void collectRec(const AvlNode* r, Node** out, int maxN, int* copied, int* total);
  // In-order search for best fit exactly as specified in spec section 15. O(log N) typical.
  Node* findRec(const AvlNode* r, int gpus, int memGB) const;
};
