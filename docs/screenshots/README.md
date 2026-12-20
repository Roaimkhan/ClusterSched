# Screenshots

This project cannot take screenshots itself (section 18). A team member must
capture these four images with a screenshot tool while the GUI runs:

1. **Dashboard mid-run** - `./clustersched` on the default `small` data set,
   a few seconds after pressing Start; shows the Nodes panel with GPU/memory
   bars, the Queues panel, and the Metrics panel with live values.
2. **Gantt at the end** - let the run finish; the full Gantt chart with one
   row per node, every job rectangle, the current-tick line and the
   "ALL JOBS FINISHED" banner in Metrics.
3. **Policy comparison** - press Policy to switch from Priority to FCFS
   (ideally on `jobs_large` after a reset) and show the changed schedule and
   metrics; both buttons' labels are visible in the top bar.
4. **Report file** - press Save Report, then open `report.txt` (or the CSV)
   next to the window so the per-job table and metric summary are visible.

Save the four images in this folder (for example `dashboard.png`,
`gantt.png`, `policy.png`, `report.png`) and link them from
`docs/documentation.md`.
