#include "AVLTree.h"

AVLTree::AVLTree() : root(nullptr) {}

AVLTree::~AVLTree() { freeRec(root); }

bool AVLTree::keyLess(const Node* a, const Node* b) {
  if (a->freeGPUs != b->freeGPUs) return a->freeGPUs < b->freeGPUs;
  return a->id < b->id;
}

int AVLTree::heightOf(const AvlNode* r) { return r == nullptr ? 0 : r->height; }

void AVLTree::updateHeight(AvlNode* r) {
  int lh = heightOf(r->left);
  int rh = heightOf(r->right);
  r->height = (lh > rh ? lh : rh) + 1;
}

AVLTree::AvlNode* AVLTree::rotateRight(AvlNode* r) {
  AvlNode* l = r->left;
  r->left = l->right;
  l->right = r;
  updateHeight(r);
  updateHeight(l);
  return l;
}

AVLTree::AvlNode* AVLTree::rotateLeft(AvlNode* r) {
  AvlNode* ri = r->right;
  r->right = ri->left;
  ri->left = r;
  updateHeight(r);
  updateHeight(ri);
  return ri;
}

AVLTree::AvlNode* AVLTree::rebalance(AvlNode* r) {
  updateHeight(r);
  int bf = heightOf(r->left) - heightOf(r->right);
  if (bf > 1) {
    if (heightOf(r->left->left) < heightOf(r->left->right)) r->left = rotateLeft(r->left);
    return rotateRight(r);
  }
  if (bf < -1) {
    if (heightOf(r->right->right) < heightOf(r->right->left)) r->right = rotateRight(r->right);
    return rotateLeft(r);
  }
  return r;
}

AVLTree::AvlNode* AVLTree::insertRec(AvlNode* r, Node* n) {
  if (r == nullptr) {
    AvlNode* fresh = new AvlNode;
    fresh->node = n;
    fresh->height = 1;
    fresh->left = nullptr;
    fresh->right = nullptr;
    return fresh;
  }
  if (keyLess(n, r->node)) r->left = insertRec(r->left, n);
  else r->right = insertRec(r->right, n);
  return rebalance(r);
}

AVLTree::AvlNode* AVLTree::findMin(AvlNode* r) {
  while (r->left != nullptr) r = r->left;
  return r;
}

AVLTree::AvlNode* AVLTree::removeRec(AvlNode* r, Node* n) {
  if (r == nullptr) return nullptr;
  if (keyLess(n, r->node)) {
    r->left = removeRec(r->left, n);
    return rebalance(r);
  }
  if (keyLess(r->node, n)) {
    r->right = removeRec(r->right, n);
    return rebalance(r);
  }
  // Found the node to delete.
  if (r->left == nullptr) {
    AvlNode* rr = r->right;
    delete r;
    return rr;
  }
  if (r->right == nullptr) {
    AvlNode* ll = r->left;
    delete r;
    return ll;
  }
  // Two children: move the in-order successor's payload up, then delete it below.
  AvlNode* succ = findMin(r->right);
  r->node = succ->node;
  r->right = removeRec(r->right, succ->node);
  return rebalance(r);
}

void AVLTree::freeRec(AvlNode* r) {
  if (r == nullptr) return;
  freeRec(r->left);
  freeRec(r->right);
  delete r;
}

void AVLTree::collectRec(const AvlNode* r, Node** out, int maxN, int* copied, int* total) {
  if (r == nullptr) return;
  collectRec(r->left, out, maxN, copied, total);
  if (*copied < maxN) {
    out[*copied] = r->node;
    (*copied)++;
  }
  (*total)++;
  collectRec(r->right, out, maxN, copied, total);
}

Node* AVLTree::findRec(const AvlNode* r, int gpus, int memGB) const {
  if (r == nullptr) return nullptr;
  if (r->node->freeGPUs < gpus) return findRec(r->right, gpus, memGB);
  Node* left = findRec(r->left, gpus, memGB);
  if (left != nullptr) return left;
  if (r->node->freeMem >= memGB) return r->node;
  return findRec(r->right, gpus, memGB);
}

void AVLTree::insert(Node* n) {
  if (n == nullptr) return;
  root = insertRec(root, n);
}

void AVLTree::remove(Node* n) {
  if (n == nullptr) return;
  root = removeRec(root, n);
}

Node* AVLTree::findBestFit(int gpus, int memGB) const { return findRec(root, gpus, memGB); }

int AVLTree::collect(Node** out, int maxN) const {
  int copied = 0;
  int total = 0;
  collectRec(root, out, maxN, &copied, &total);
  return total;
}

void AVLTree::clear() { freeRec(root); root = nullptr; }

int AVLTree::height() const { return heightOf(root); }
