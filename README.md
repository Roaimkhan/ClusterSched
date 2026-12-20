# ClusterSched: AI Computing Resource Allocation System

## Short Description

ClusterSched is a tick-based simulator of an AI GPU cluster scheduler, in the
spirit of Kubernetes/Slurm resource allocation. Jobs with priorities,
durations and ML-pipeline dependencies are packed onto a small cluster of GPU
nodes using hand-written data structures (queue, heap, hash table, AVL tree,
graph), with a live SFML dashboard, policy comparison (Priority vs FCFS),
metrics and report export. C++17, no STL containers, every structure
implemented from scratch.

## Features

- Load cluster nodes and jobs from plain text files
- Simulation controls: Start/Pause, Step, 1x/2x/5x speed, live tick counter
- Priority scheduling with optional aging, or FCFS - one click to switch
- Best-fit node selection (smallest node that fits) via an AVL tree
- Job dependencies through a DAG; cycles are detected with Kahn's algorithm
  and rejected on load (plus oversize jobs, unknown parents, malformed lines
  and missing files are all handled without crashing)
- Metrics: average wait, average turnaround, GPU utilization, makespan,
  jobs done/total, rejected count
- Save Report writes `report.txt` and `report.csv`
- Four data sets (small, deps, cycle, large) and an Add Random Job button
- Gantt chart of finished and running jobs per node

## DSA Concepts Used

1. **Queue** (linked list, the one linear structure) - completed-job log,
   hold queue during scheduling, Kahn's work queue. O(1) enqueue/dequeue.
2. **Binary Heap** (raw array inside the class, comparator function pointer) -
   pending jobs by policy, running jobs by finish time, submit jobs by submit
   tick. O(log n) push/pop, O(n) rebuild for aging and policy switches.
3. **Hash Table** (separate chaining, Knuth multiplicative hash, rehash at
   load factor 0.75) - job and node lookup by id, graph adjacency lists.
   O(1) average.
4. **AVL Tree** (keyed by `(freeGPUs, nodeId)`) - balanced best-fit search
   for the smallest node that fits a job. O(log N) insert/delete/search.
5. **Graph** (directed adjacency list) - job dependency DAG; Kahn's
   algorithm both orders ready jobs and detects cycles. O(V + E).

Complexity table and justification: [docs/complexity.md](docs/complexity.md).

## Installation / How to Run

Requirements: a C++17 compiler, GNU make, and **SFML 2.x or SFML 3.x**
development libraries (`libsfml-dev` on Debian/Ubuntu ships 2.x; a source
build in `/usr/local` is typically 3.x). The GUI source compiles against
both: the SFML 2 code path matches the spec exactly, and small
`#if SFML_VERSION_MAJOR >= 3` guards cover the SFML 3 API renames
(`Font::openFromFile`, `Text(font, ...)`, `Vector2f` positions,
`VideoMode(Vector2u)`, optional-returning `pollEvent` with `is/getIf`,
`Mouse::Button::Left`).

```bash
# build the GUI application and the test binary
make            # g++ -std=c++17 -Wall -Wextra -g src/*.cpp modules/*.cpp -o clustersched -lsfml-graphics -lsfml-window -lsfml-system
make run_tests  # g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined tests/test_structures.cpp src/Scheduler.cpp modules/*.cpp -o run_tests

# run (from the repository root, so data/ is found)
./clustersched
./run_tests

# regenerate the large data set (fixed seed, already committed)
make gen_jobs
```

The window opens on `data/nodes.txt` + `data/jobs_small.txt`. Top-bar
buttons: Start/Pause, Step, Speed, Policy, Aging (priority only), Dataset,
Add Random Job, Save Report.

**Troubleshooting - `undefined reference to sf::...` at link time:** your
SFML headers and libraries are different versions (for example SFML 3
headers in `/usr/local/include` next to SFML 2 libraries from
`libsfml-dev`). The Makefile auto-detects a local SFML under
`/usr/local/lib*` and links it with `-L`/`-rpath` so both sides match;
otherwise it links the system SFML 2. If the error persists, make sure
headers and libraries come from the same install (`sudo apt install
libsfml-dev` for the system version, or remove the local copy under
`/usr/local/include/SFML` + `/usr/local/lib/libsfml*`), then `make clean
&& make`.

## Input Format

`data/nodes.txt` - one node per line, `#` comments allowed:

```
# name gpus memGB
node-1 8 256
node-2 4 128
node-3 2 64
```

Job files - one job per line:

```
# id name gpus memGB duration priority submitTick deps
1 prep-data 0 16 3 2 0 -
2 train-resnet 4 64 10 5 1 1
```

- `priority` is 1 (low) to 5 (high), `duration` is in ticks (>= 1)
- `deps` is a comma-separated list of parent job ids, or `-`
- ids must be unique; a job bigger than every node is rejected on load

## Output Format

`report.txt` (after Save Report):

```
ClusterSched report
Policy: priority

ID   Name             Node     Start    End   Wait Status         Reason
1    prep-data        node-1       0      3      0 DONE
6    oversize         -           -1     -1     -1 REJECTED       exceeds every node

Metrics
done=5 rejected=1 total=6
avgWait=0.60 avgTurnaround=4.60 makespan=6 gpuUtil=92.9%
```

`report.csv` - the same per-job rows with a header line:

```
id,name,node,start,end,wait,status,reason
1,prep-data,node-1,0,3,0,DONE,
```

The test suite prints one `PASS`/`FAIL` line per check and a final count; it
exits non-zero if anything fails. Real result: `108 passed, 0 failed`.

## Code Highlights

- **`modules/Heap.h/.cpp`** - one class, four comparators
  (`byPriority`, `byFcfs`, `byEndTick`, `bySubmitTick`); the id tie-breaker
  makes every run deterministic, which is how the expected schedules in the
  spec are asserted exactly.
- **`modules/AVLTree.cpp`** - rotations plus the in-order `findBestFit`
  search with pruning: go right when a node is too small on GPUs, try the
  left subtree for a smaller fit, then walk successors when memory is short.
- **`src/Scheduler.cpp`** - the four-step tick (finish, submit, age,
  schedule) exactly as specified, including the hold queue that gives simple
  backfilling.
- **`modules/Graph.cpp`** - Kahn's pass over a copy of the indegree counts;
  anything left with `kahnIn > 0` sits on or behind a cycle.
- **`src/Gui.cpp`** - every panel reads through Scheduler snapshot methods;
  nothing on screen is hard-coded.

## Future Improvements

- A sixth structure (Trie) for job-name search
- Preemption and multiple resource types (spec marks these out of scope)
- Drag-and-drop file loading instead of the hard-coded data set list
- Larger generated clusters with more realistic workload traces
