#pragma once

template <typename V>
class HashTable {
public:
  HashTable(int initialCap = 64) {
    cap = initialCap > 0 ? initialCap : 64;
    count = 0;
    buckets = new Entry*[cap];
    for (int i = 0; i < cap; i++) buckets[i] = nullptr;
  }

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

  bool contains(int key) const {
    unsigned idx = index(key);
    for (Entry* e = buckets[idx]; e != nullptr; e = e->next) {
      if (e->key == key) return true;
    }
    return false;
  }

  int size() const { return count; }

  void forEach(void (*fn)(V& value, void* ctx), void* ctx) {
    for (int i = 0; i < cap; i++) {
      for (Entry* e = buckets[i]; e != nullptr; e = e->next) fn(e->value, ctx);
    }
  }

  void forEach(void (*fn)(const V& value, void* ctx), void* ctx) const {
    for (int i = 0; i < cap; i++) {
      for (Entry* e = buckets[i]; e != nullptr; e = e->next) fn(e->value, ctx);
    }
  }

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

  unsigned index(int key) const {
    return ((unsigned)key * 2654435761u) % (unsigned)cap;
  }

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
