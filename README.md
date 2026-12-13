# Multi-Algorithm CPU Scheduler (CPEOPS Endterm Project 1)

A C11 CLI program targeting **Kali Linux** that simulates 5 CPU scheduling algorithms following the conventions of **Operating System Concepts, 10th Edition** (Silberschatz, Galvin, & Gagne, Chapter 5):

1. **First Come First Serve (FCFS)** — non-preemptive FIFO (§5.3.1)
2. **Shortest Job First (SJF)** — non-preemptive, FCFS tie-breaking (§5.3.2)
3. **Round Robin (RR)** — preemptive circular FIFO queue with configurable time quantum `q` (default `1`, §5.3.4)
4. **Priority Scheduling** — non-preemptive, lower integer = higher priority, FCFS tie-breaking (§5.3.3)
5. **Priority Scheduling with Aging** — decrements effective numeric priority by `1` (floor `0`) every `AGING_THRESHOLD` (`5`) waiting time units to prevent starvation (§5.3.3)

## Directory Layout

- `include/scheduler.h` — `Process`, `GanttSegment`, `ScheduleResult`, and algorithm/CLI declarations
- `src/` — modular C11 implementation (`algorithms.c`, `cli.c`, `render.c`, `main.c`)
- `tests/` — automated C11 unit & integration tests (textbook worked examples + 10-process workload + edge cases)
- `scripts/` — Kali Linux Docker test runner, deterministic 10-process workload + Mermaid Gantt emitter, and `.zip` packager
- `bin/` — compiled binaries and submission archive
- `docs/report.md` — 8-section Markdown project report with numeric Mermaid Gantt charts

## Build & Run (Kali Linux)

```bash
make build      # compiles bin/scheduler with gcc -std=c11 -Wall -Wextra -Werror
make run        # runs interactive 10-process CLI
make test       # compiles and runs automated test suite
make zip        # creates bin/process-scheduling-demo.zip for submission
make test-kali  # runs clean build, tests, and packaging inside kalilinux/kali-rolling Docker container
```
