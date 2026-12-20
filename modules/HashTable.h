#pragma once

// HashTable.h - separate-chaining hash table with int keys (header-only template).
// Index = ((unsigned)key * 2654435761u) % cap; rehash at load factor 0.75 (spec section 14).

template <typename V>
class HashTable {
public:
  // Creates a table with initialCap buckets (default 64). O(1).
  HashTable(int initialCap = 64) {
    cap = initialCap > 0 ? initialCap : 64;
    count = 0;
    buckets = new Entry*[cap];
    for (int i = 0; i < cap; i++) buckets[i] = nullptr;
  }

  // Frees every entry; values are not owned. O(n).
  ~HashTable() {
    for (int i = 0; i < cap; i++) {
      Entry* e = buckets[i];
      while (e != nullptr) {
        Entry* next = e->next;
        delete e;
        e = next;
      }
    }
    delete[] buckets;
  }

  // Inserts key unless it already exists; rehashes at load factor 0.75. O(1) average.
  bool put(int key, const V& v) {
    if (contains(key)) return false;
    if (count + 1 > cap * 3 / 4) grow();
    unsigned idx = index(key);
    Entry* e = new Entry;
    e->key = key;
    e->value = v;
    e->next = buckets[idx];
    buckets[idx] = e;
    count++;
    return true;
  }

  // Copies the value stored for key into out; false when absent. O(1) average.
  bool get(int key, V& out) const {
    unsigned idx = index(key);
    for (Entry* e = buckets[idx]; e != nullptr; e = e->next) {
      if (e->key == key) {
        out = e->value;
        return true;
      }
    }
    return false;
  }

  // True when key is present. O(1) average.
  bool contains(int key) const {
    unsigned idx = index(key);
    for (Entry* e = buckets[idx]; e != nullptr; e = e->next) {
      if (e->key == key) return true;
    }
    return false;
  }

  // Number of stored keys. O(1).
  int size() const { return count; }

  // Visits every stored value in bucket order. O(n).
  void forEach(void (*fn)(V& value, void* ctx), void* ctx) {
    for (int i = 0; i < cap; i++) {
      for (Entry* e = buckets[i]; e != nullptr; e = e->next) fn(e->value, ctx);
    }
  }

  // Const overload used by const readers such as saveReport. O(n).
  void forEach(void (*fn)(const V& value, void* ctx), void* ctx) const {
    for (int i = 0; i < cap; i++) {
      for (Entry* e = buckets[i]; e != nullptr; e = e->next) fn(e->value, ctx);
    }
  }

  // Frees all entries and keeps the bucket array (used by Scheduler::reset). O(n).
  void clear() {
    for (int i = 0; i < cap; i++) {
      Entry* e = buckets[i];
      while (e != nullptr) {
        Entry* next = e->next;
        delete e;
        e = next;
      }
      buckets[i] = nullptr;
    }
    count = 0;
  }

private:
  struct Entry { int key; V value; Entry* next; };
  Entry** buckets;
  int cap, count;

  // Bucket index for key. O(1).
  unsigned index(int key) const {
    return ((unsigned)key * 2654435761u) % (unsigned)cap;
  }

  // Doubles the bucket array and relinks every entry. O(n).
  void grow() {
    int newCap = cap * 2;
    Entry** fresh = new Entry*[newCap];
    for (int i = 0; i < newCap; i++) fresh[i] = nullptr;
    for (int i = 0; i < cap; i++) {
      Entry* e = buckets[i];
      while (e != nullptr) {
        Entry* next = e->next;
        unsigned idx = ((unsigned)e->key * 2654435761u) % (unsigned)newCap;
        e->next = fresh[idx];
        fresh[idx] = e;
        e = next;
      }
    }
    delete[] buckets;
    buckets = fresh;
    cap = newCap;
  }
};
