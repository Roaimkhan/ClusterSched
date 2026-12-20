# Complexity notes

Every operation in ClusterSched, its cost, and where it is used.

| Operation | Cost | Used by |
| --- | --- | --- |
| Queue enqueue / dequeue | O(1) | completed-job log, hold queue during a scheduling pass, Kahn's work queue |
| Heap push / pop | O(log n) | pending, running and submit heaps |
| Heap rebuild (aging, policy switch) | O(n) | bottom-up heapify each tick while aging is on |
| Hash lookup / insert | O(1) average | job-by-id and node-by-id lookup, graph adjacency |
| Hash rehash (load factor 0.75) | O(n) | HashTable::grow when the table fills |
| AVL insert / delete / search | O(log N) with N nodes | node index keyed by (freeGPUs, nodeId) |
| AVL best fit (`findBestFit`) | O(log N) typical, O(N) worst case | scheduler picks the smallest node that fits |
| Graph build `addEdge` | O(1) per edge, O(V + E) total | dependency DAG built on load |
| Cycle check (Kahn) | O(V + E) | load-time rejection of dependency cycles |
| One simulation tick | O(k log n) for k jobs started or finished | `Scheduler::step` |
| Metrics | O(J) | recomputed on demand over all jobs |
| Report write | O(J log J) | id sort plus one pass |

## Honest notes

- **`findBestFit` worst case.** Typical cost is O(log N): the search prunes the
  left subtree when a node is too small on GPUs. When many nodes fail only on
  memory, the walk visits the in-order successors and degrades toward O(N).
  With a handful of cluster nodes this never matters in practice.
- **Aging is O(n) per tick** because every pending job's effective priority is
  updated and the heap is rebuilt with a bottom-up heapify.
- **Memory.** Every structure allocates with `new` and frees with `delete` in
  its destructor (`Queue` frees its nodes, `JobHeap` its raw array, `HashTable`
  its entries, `AVLTree` its AVL nodes, `Graph` its edges, `Scheduler` every
  Job and Node it owns). The test binary is built with
  `-fsanitize=address,undefined` and runs leak-free.

## Where each structure earns its place

| Structure | Type | Why |
| --- | --- | --- |
| Queue (linked list) | linear (the only one) | FIFO completed log, hold queue, Kahn work queue |
| Binary Heap (array, comparator function pointer) | non-linear | pending jobs by policy, running jobs by finish time, submit jobs by submit tick |
| Hash Table (separate chaining) | non-linear | job/node lookup by id, graph adjacency lists |
| AVL Tree | non-linear | best-fit node search on (freeGPUs, nodeId) |
| Graph (adjacency list, directed) | non-linear | job dependency DAG; Kahn's pass detects cycles |

The heap's raw array is internal to `JobHeap`; there is no separate shared
vector class, so Queue stays the single linear structure.
