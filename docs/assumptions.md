# Assumptions

Where the design document was ambiguous, this is the simplest reading that was
taken, per section 18 of the spec.

1. **Metrics are computed on demand.** Section 5 step 4 mentions a per-tick
   utilization sample, but section 15 defines the exact formulas over DONE
   jobs. `Scheduler::metrics()` recomputes from the jobs each time it is
   called; no sample array is stored.
2. **`HashTable::forEach` gained a const overload.** Section 14 gives a
   non-const `forEach` but also declares `saveReport(...) const`, which must
   iterate the job table. The original signature is kept unchanged; the const
   overload only adds read access.
3. **`clear()` added to HashTable, AVLTree and Graph.** `Scheduler::reset()`
   (section 14) must free everything, and none of these three has any other
   way to empty itself through the specified interface. `Queue` and `JobHeap`
   are emptied through their existing `dequeue`/`pop` methods, so no `clear()`
   was added to them.
4. **`AVLTree::height()` added as a public test hook.** Section 9 requires a
   test that sorted inserts trigger rotations; balance is only observable
   through the height.
5. **`Scheduler::getJob` / `getNode` added.** Section 17 requires asserting
   per-job statuses and rejection reasons (for example "dependency cycle"),
   and no specified method exposes a job by id. The GUI does not use them.
6. **Snapshot functions return the total count** (and copy at most `maxN`
   pointers). The GUI needs the real total for the "plus N more" lines of
   section 16.
7. **Kahn reason guard.** A job that is already `REJECTED` (for example
   "exceeds every node") keeps its original reason even if `kahnIn > 0`;
   only jobs that are not yet rejected get "dependency cycle".
8. **FCFS tie-break** is earlier `submitTick`, then lower id, exactly the
   `byFcfs` comparator of section 14; the id tie-breaker keeps runs
   deterministic so the section 17 tables match exactly.
9. **Aging state is mirrored in `AppState`.** Section 14 has `setAging` but no
   getter, so the GUI keeps its own `agingOn` flag for the button label.
10. **Section 7's "Load Files" button** is superseded by section 16's
    `Dataset` button (hard-coded list of four data sets, no file dialog).
11. **Random job ids start at 1000** (GUI counter) so they can never collide
    with ids from the data files; `addJob` still guards against duplicates.
12. **Gantt chart width** is the panel width minus an 80 px node-label
    gutter, and bars are clamped to the panel; otherwise a job running longer
    than `tick + 5` would draw past the window.
13. **`loadJobs` keeps dependency text in a local array** during load (max
    1024 lines) because `HashTable::forEach` does not expose keys; the array
    is freed before `loadJobs` returns.
14. **Add Random Job rejection**: a random job that exceeds the largest node
    is stored as `REJECTED` (so it shows in the rejected count) instead of
    being pushed to the submit heap, mirroring load-time behaviour.
15. **`docs/documentation.md`** is the handbook documentation page of section
    10 deliverable 4, and **`docs/policy-comparison.md`** records the
    section 17 requirement to log both policies' numbers for `jobs_large`.
16. **The GUI compiles against both SFML 2.x and SFML 3.x.** Section 0
    requires SFML 2.x, so that remains the primary code path; the developer
    machine had SFML 3 installed in `/usr/local`, so `src/Gui.cpp` and
    `src/main.cpp` carry small `#if SFML_VERSION_MAJOR >= 3` guards for the
    SFML 3 renames (openFromFile, Text constructor, Vector2f positions,
    VideoMode(Vector2u), optional pollEvent with is/getIf, Mouse::Button).
    Verified with `-fsyntax-only` against the real 2.5.1, 2.6.1 and 3.0.1
    headers. No algorithmic or spec-visible behaviour differs between the
    two paths.
