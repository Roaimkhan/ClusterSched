# ClusterSched - Project Documentation

## Overview

ClusterSched is a tick-based simulator of an AI GPU cluster scheduler, the
kind of resource allocator used behind Kubernetes and Slurm to pack machine
learning jobs onto GPUs. Users load cluster nodes and a job list (including
ML-pipeline dependencies), run a simulation with Start/Pause/Step and speed
control, switch between Priority and FCFS scheduling policies, and watch live
metrics - average wait, average turnaround, GPU utilization, makespan and
completion counts - on an SFML dashboard. The whole thing is written in C++17
with five data structures implemented by hand and zero STL containers.

## Tech Stack

- **Language:** C++17, compiled with `g++ -Wall -Wextra -g`
- **GUI:** SFML 2.x (`sfml-graphics`, `sfml-window`, `sfml-system`), single
  1280x720 window at 60 FPS, one bundled DejaVu Sans font
- **Build:** plain `Makefile` wrapping the exact g++ commands from the spec
- **Testing:** assert-style test binary with AddressSanitizer +
  UndefinedBehaviorSanitizer
- **Data:** plain text files for nodes, jobs and reports

## Key Features

- Load cluster nodes and jobs from text files, with graceful handling of
  malformed lines, duplicate ids, missing files, unknown parents and
  dependency cycles (never crashes; reports through `lastMessage`)
- Tick-based simulation with Start/Pause, Step, and 1x/2x/5x speed control
- Priority scheduling (with optional aging) and FCFS, both using the same
  best-fit node selection
- Job dependencies via a DAG; Kahn's algorithm rejects cycles on load
- Best-fit node packing: smallest node that still fits, mirroring the
  kube-scheduler filter-then-score idea
- Live metrics: average wait, average turnaround, GPU utilization, makespan,
  jobs done/total, rejected count
- Save Report writes `report.txt` and `report.csv`
- Add Random Job button injects work mid-run
- Four hard-coded data sets (small, deps, cycle, large) switchable in the GUI

## DSA Concepts Applied

| Structure | Where | Why |
| --- | --- | --- |
| Queue (linked list, linear) | completed-job log, hold queue, Kahn work queue | O(1) FIFO |
| Binary Heap (array + comparator function pointer) | pending jobs by policy, running jobs by finish time, submit jobs by submit tick | O(log n) extract-best |
| Hash Table (separate chaining) | job/node lookup by id, graph adjacency | O(1) average lookup |
| AVL Tree | nodes keyed by (freeGPUs, nodeId) | O(log N) balanced best-fit search |
| Graph (adjacency list, directed) | job dependency DAG | Kahn's algorithm gives ready jobs and detects cycles |

Full complexity table: [complexity.md](complexity.md).

## How It Works

One call to `Scheduler::step()` advances one tick, always in this order:

1. **Finish** - every running job whose `endTick <= now` completes: its GPUs
   and memory return to the node (the AVL entry is removed and reinserted
   under the new key), the job is appended to the completed log, and each
   child's indegree drops; a child whose last parent just finished enters the
   pending heap.
2. **Submit** - every job whose `submitTick <= now` leaves the submit heap:
   no parents means PENDING, otherwise WAITING_DEPS.
3. **Aging** (priority policy only) - each pending job gets
   `effPriority = priority + waited / 5`, then the heap is rebuilt bottom-up.
4. **Schedule** - pending jobs are popped in policy order and placed with
   `findBestFit` (smallest free GPU count that also has enough memory). Jobs
   that fit nothing go to the hold queue and are retried next tick - simple
   backfilling - so smaller jobs behind them can still run.

The GUI reads exclusively through snapshot methods (`snapshotNodes`,
`snapshotPending`, `snapshotRunning`, `snapshotWaitingDeps`, `metrics`,
`completedLog`); every number on screen comes from the Scheduler.

## Sample Output

Test suite (real output, `108 passed, 0 failed` under ASan):

```
-- scenario jobs_small (priority) --
PASS load nodes.txt succeeds
PASS job 1 prep-data: node-1, ticks 0..3, wait 0
PASS job 4 eval-quick: node-3, ticks 4..6, wait 3
PASS job 6 reason is 'exceeds every node'
PASS average wait is 0.6
PASS average turnaround is 4.6
PASS makespan is 6
PASS GPU utilization is 92.9 percent
...
-- scenario jobs_deps (dependency chain) --
PASS prep runs on node-3 ticks 0..3
PASS train runs on node-2 ticks 3..13
PASS eval runs on node-3 ticks 13..17
PASS deps average wait is 5.33
PASS deps makespan is 17
PASS deps GPU utilization is 18.5 percent
...
INFO priority avgWait=27.93 avgTurnaround=35.12 util=32.1%
INFO fcfs avgWait=31.68 avgTurnaround=38.88 util=30.6%
108 passed, 0 failed
```

`report.txt` after running `jobs_small`:

```
ClusterSched report
Policy: priority

ID   Name             Node     Start    End   Wait Status         Reason
1    prep-data        node-1       0      3      0 DONE
2    train-big        node-1       0      6      0 DONE
...
Metrics
done=5 rejected=1 total=6
avgWait=0.60 avgTurnaround=4.60 makespan=6 gpuUtil=92.9%
```

GUI screenshots: see [screenshots/README.md](screenshots/README.md).

## Performance Notes

- One tick costs O(k log n) for the k jobs started or finished in it.
- `findBestFit` is O(log N) typical; when many nodes fail only on memory it
  walks in-order successors and degrades toward O(N) - honest worst case,
  documented in [complexity.md](complexity.md).
- Aging costs an O(n) heap rebuild per tick; policies switch with the same
  rebuild.
- The test binary runs clean under AddressSanitizer and
  UndefinedBehaviorSanitizer (no leaks, no errors).
- Measured policy comparison on 40 jobs: priority avg wait 27.93 vs FCFS
  31.68 - see [policy-comparison.md](policy-comparison.md).
