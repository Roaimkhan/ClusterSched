#pragma once

#include "Models.h"

class AVLTree {
public:
  AVLTree();
  ~AVLTree();

  void insert(Node* n);
  void remove(Node* n);
  Node* findBestFit(int gpus, int memGB) const;
  int collect(Node** out, int maxN) const;
  void clear();
  int height() const;

private:
  struct AvlNode { Node* node; int height; AvlNode* left; AvlNode* right; };
  AvlNode* root;

  static bool keyLess(const Node* a, const Node* b);
  static int heightOf(const AvlNode* r);
  static void updateHeight(AvlNode* r);
  static AvlNode* rotateRight(AvlNode* r);
  static AvlNode* rotateLeft(AvlNode* r);
  static AvlNode* rebalance(AvlNode* r);
  static AvlNode* insertRec(AvlNode* r, Node* n);
  static AvlNode* removeRec(AvlNode* r, Node* n);
  static AvlNode* findMin(AvlNode* r);
  static void freeRec(AvlNode* r);
  static void collectRec(const AvlNode* r, Node** out, int maxN, int* copied, int* total);
  Node* findRec(const AvlNode* r, int gpus, int memGB) const;
};
