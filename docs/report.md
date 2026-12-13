# Multi-Algorithm CPU Scheduler

---

## 1. Title Page

| Field | Details |
| --- | --- |
| **Project Title** | Multi-Algorithm CPU Scheduler |
| **Course Name & Code** | Operating Systems — CPEOPS (1st Semester, A.Y. 2025–2026) |
| **Project** | Endterm Project 1 |
| **Members** | Aquino, Marianne<br>Baritos, Ashley Kate<br>Dela Cruz, Earl Justine<br>Encabo, Justin Jacob<br>Lapinozo, Ashley Marie<br>Nombres, Yezeah |
| **Submission Date** | December 18, 2026 |
| **Repository** | `https://github.com/vanta-jack/process-scheduling-demo` |

---

## 2. Project Overview

### Objective
Design and implement a modular C11 command-line CPU scheduling simulator that accepts 10 process IDs with arrival time, burst time, and priority number; executes five classical CPU scheduling algorithms individually or all at once on the same dataset; renders a horizontal Gantt chart for each schedule; and computes per-process and aggregate scheduling metrics (Average Waiting Time, Average Turnaround Time, and Throughput).

### Language & Tools
- **Language Standard:** C11 (`gcc -std=c11 -Wall -Wextra -Werror`, standard C library only)
- **Build System:** GNU Make (`Makefile`)
- **Target Distribution & Test Environment:** Kali Linux Rolling (`kalilinux/kali-rolling` minimal Docker container, GCC 16.2.0, GNU Make 4.4.1, Zip 3.0)
- **Textbook Reference:** *Operating System Concepts, 10th Edition* (Silberschatz, Galvin, & Gagne, 2018), Chapter 5: CPU Scheduling

### Core Logic
The program collects 10 unique processes (`P1`–`P10`) with validated integer parameters (`arrivalTime >= 0`, `burstTime > 0`, `priority >= 0`). The user selects either a single algorithm (options 1–5) or all 5 algorithms at once (option 6). Priority values are used exclusively by Priority Scheduling and Priority Scheduling with Aging. The Round Robin time quantum `q` (default `1`, must be `> 0`) is prompted only when Round Robin is selected (options 3 or 6). Every algorithm runs on an isolated copy of the 10-process input array so repeated runs remain deterministic.

---

## 3. System Design & Data Structures

### Core Data Structures (`include/scheduler.h`)
- **`Process` (`typedef struct Process`):** Holds all 8 required scheduling fields:
  - `pid` — positive unique process identifier
  - `arrivalTime` — time unit when the process enters the ready queue (`>= 0`)
  - `burstTime` — total CPU burst required (`> 0`)
  - `priority` — static base priority (`>= 0`; lower integer = higher urgency per *OSC 10e* §5.3.3)
  - `remainingTime` — remaining CPU burst during simulation
  - `completionTime` — timestamp when the process finishes execution
  - `waitingTime` — total time spent waiting in the ready queue
  - `turnaroundTime` — total elapsed time from arrival to completion
- **`GanttSegment` (`typedef struct GanttSegment`):** Records contiguous execution slices `{ pid, startTime, endTime }`, using `GANTT_IDLE_PID (-1)` to represent explicit CPU idle gaps.
- **`ScheduleResult` (`typedef struct ScheduleResult`):** Bundles the algorithm name, per-process results array, dynamic `GanttSegment` timeline, `totalCompletionTime`, `avgWaitingTime`, `avgTurnaroundTime`, and `throughput`.

### Modular Architecture
- `include/scheduler.h` — Shared constants (`NUM_PROCESSES = 10`, `AGING_THRESHOLD = 5`, `DEFAULT_TIME_QUANTUM = 1`), data structures, and function declarations.
- `src/algorithms.c` — Five isolated scheduling functions (`runFCFS`, `runSJF`, `runRoundRobin`, `runPriority`, `runPriorityWithAging`) plus timeline coalescing and metric finalization.
- `src/cli.c` — Line-based input validation (`fgets` + `strtol`), duplicate PID checks, menu selection, and Round Robin quantum prompt.
- `src/render.c` — Horizontal ASCII Gantt chart renderer, per-process metric tables, 5-algorithm comparison summary, and numeric Mermaid `gantt` exporter.
- `src/main.c` — Clean orchestration loop connecting CLI input, algorithm dispatch, and output rendering.

### Algorithm Flows (*Operating System Concepts, 10th Edition*, Chapter 5)
1. **FCFS (§5.3.1):** Sorts process indices by `(arrivalTime ASC, inputOrder ASC)` via stable insertion sort; dispatches each process non-preemptively to completion, emitting `IDLE` segments whenever `currentTime < arrivalTime`.
2. **SJF — Non-Preemptive (§5.3.2):** At each dispatch point, selects the arrived unfinished process with the smallest `burstTime`, breaking ties by FCFS (`arrivalTime ASC`, then input order). *(The textbook designates the preemptive variant separately as SRTF.)*
3. **Round Robin (§5.3.4):** Maintains a circular FIFO ring buffer (`head`, `tail`, `size`) and time quantum `q`. Each dispatched process runs for `min(remainingTime, q)`. Processes arriving at or before the updated `currentTime` are enqueued **before** re-appending a preempted process to the tail of the ready queue.
4. **Priority Scheduling — Non-Preemptive (§5.3.3):** At each dispatch point, selects the arrived unfinished process with the lowest numeric `priority` (lower integer = higher urgency), breaking ties by FCFS.
5. **Priority Scheduling with Aging (§5.3.3):** Prevents starvation (indefinite blocking) by dynamically improving the priority of waiting processes according to the aging formula below before each dispatch decision.

---

## 4. Implementation Details

### Gantt Chart Generation Logic
- Each algorithm tracks `currentTime` in a loop and appends a `GanttSegment` for every CPU execution burst or idle gap (`GANTT_IDLE_PID`). Contiguous segments belonging to the same PID are coalesced automatically.
- `renderGanttChart()` renders horizontal Silberschatz-style boxes (`| P1 | IDLE | P2 |`) with boundary timestamps aligned directly beneath each vertical `+` divider, automatically wrapping timelines longer than 10 segments onto clean continuation rows.
- `renderMermaidGantt()` exports the exact same `GanttSegment` array as Mermaid `gantt` blocks configured with `dateFormat X`, `axisFormat %s`, `todayMarker off`, and `displayMode: compact` so numeric CPU time units render without calendar dates.

### Aging Formula (`#define AGING_THRESHOLD 5`)
To prevent starvation without adding an unrequested CLI prompt, the aging threshold is defined as a fixed constant `AGING_THRESHOLD = 5` and displayed in the Priority with Aging output header. At dispatch time `currentTime`, each arrived waiting process receives an effective priority:

```text
waitTime          = currentTime - arrivalTime
effectivePriority = max(0, priority - floor(waitTime / AGING_THRESHOLD))
```

For every 5 time units spent waiting in the ready queue, a process's numeric priority decreases by 1 (clamped at floor `0`, highest urgency), guaranteeing that low-priority processes eventually outrank newly arriving higher-priority processes. Ties break by base `priority`, then FCFS.

### Mathematical Formulas (*OSC 10e* §5.2)
For each process `i` in `1..N`:
- **Turnaround Time:** `TAT_i = CT_i - AT_i`
- **Waiting Time:** `WT_i = TAT_i - BT_i`
- **Average Waiting Time:** `Avg WT = (1 / N) * sum(WT_i)`
- **Average Turnaround Time:** `Avg TAT = (1 / N) * sum(TAT_i)`
- **Throughput:** `Throughput = N / Total Completion Time`, where `Total Completion Time = max(CT_i)`

### Input Validation & Error Handling
All numeric prompts use `fgets()` followed by `strtol()` with strict trailing-character and range validation, preventing `scanf()` buffer-stuck loops. The CLI rejects non-numeric text, blank lines (except when accepting the default RR quantum `1`), duplicate PIDs, negative arrival times, `burstTime <= 0`, and RR `quantum <= 0`.

---

## 5. Algorithmic Comparison (10-Process Test Case)

### 10-Process Reference Workload
This 10-process dataset exercises an explicit CPU idle gap (`[4, 5]`), simultaneous arrivals (`P2` and `P3` at `t = 5`), mixed burst lengths (`2` to `7`), and a low-priority early arrival (`P2`, `PR = 5`) that suffers starvation-like delay under plain Priority Scheduling and is rescued under Priority with Aging (`AGING_THRESHOLD = 5`). Round Robin is evaluated with time quantum `q = 3`.

| PID | Arrival Time | Burst Time | Priority (lower = higher) |
| --- | ---: | ---: | ---: |
| P1 | 0 | 4 | 3 |
| P2 | 5 | 3 | 5 |
| P3 | 5 | 6 | 2 |
| P4 | 7 | 2 | 1 |
| P5 | 9 | 5 | 3 |
| P6 | 11 | 4 | 2 |
| P7 | 13 | 7 | 4 |
| P8 | 16 | 2 | 1 |
| P9 | 18 | 3 | 2 |
| P10 | 20 | 4 | 3 |

### Algorithmic Comparison Summary (6×4 Table)

| Algorithm | Avg Waiting Time | Avg Turnaround Time | Throughput (proc/unit) |
| --- | ---: | ---: | ---: |
| First Come First Serve (FCFS) | 8.80 | 12.80 | 0.2439 |
| Shortest Job First (SJF - Non-Preemptive) | 6.00 | 10.00 | 0.2439 |
| Round Robin (RR, q = 3) | 10.50 | 14.50 | 0.2439 |
| Priority Scheduling (Non-Preemptive) | 7.90 | 11.90 | 0.2439 |
| Priority Scheduling with Aging (W = 5) | 7.60 | 11.60 | 0.2439 |

### Numeric Mermaid Gantt Charts

#### 5.1 First Come First Serve (FCFS)
```mermaid
---
displayMode: compact
---
gantt
    title First Come First Serve (FCFS)
    dateFormat X
    axisFormat %s
    todayMarker off
    section CPU
    P1 :s0, 0, 4s
    section Idle
    IDLE :crit, s1, after s0, 1s
    section CPU
    P2 :s2, after s1, 3s
    P3 :s3, after s2, 6s
    P4 :s4, after s3, 2s
    P5 :s5, after s4, 5s
    P6 :s6, after s5, 4s
    P7 :s7, after s6, 7s
    P8 :s8, after s7, 2s
    P9 :s9, after s8, 3s
    P10 :s10, after s9, 4s
```

#### 5.2 Shortest Job First (SJF — Non-Preemptive)
```mermaid
---
displayMode: compact
---
gantt
    title Shortest Job First (SJF - Non-Preemptive)
    dateFormat X
    axisFormat %s
    todayMarker off
    section CPU
    P1 :s0, 0, 4s
    section Idle
    IDLE :crit, s1, after s0, 1s
    section CPU
    P2 :s2, after s1, 3s
    P4 :s3, after s2, 2s
    P5 :s4, after s3, 5s
    P6 :s5, after s4, 4s
    P8 :s6, after s5, 2s
    P9 :s7, after s6, 3s
    P10 :s8, after s7, 4s
    P3 :s9, after s8, 6s
    P7 :s10, after s9, 7s
```

#### 5.3 Round Robin (RR, q = 3)
```mermaid
---
displayMode: compact
---
gantt
    title Round Robin (RR)
    dateFormat X
    axisFormat %s
    todayMarker off
    section CPU
    P1 :s0, 0, 4s
    section Idle
    IDLE :crit, s1, after s0, 1s
    section CPU
    P2 :s2, after s1, 3s
    P3 :s3, after s2, 3s
    P4 :s4, after s3, 2s
    P5 :s5, after s4, 3s
    P6 :s6, after s5, 3s
    P3 :s7, after s6, 3s
    P7 :s8, after s7, 3s
    P8 :s9, after s8, 2s
    P5 :s10, after s9, 2s
    P9 :s11, after s10, 3s
    P6 :s12, after s11, 1s
    P10 :s13, after s12, 3s
    P7 :s14, after s13, 3s
    P10 :s15, after s14, 1s
    P7 :s16, after s15, 1s
```

#### 5.4 Priority Scheduling (Non-Preemptive)
```mermaid
---
displayMode: compact
---
gantt
    title Priority Scheduling (Non-Preemptive)
    dateFormat X
    axisFormat %s
    todayMarker off
    section CPU
    P1 :s0, 0, 4s
    section Idle
    IDLE :crit, s1, after s0, 1s
    section CPU
    P3 :s2, after s1, 6s
    P4 :s3, after s2, 2s
    P6 :s4, after s3, 4s
    P8 :s5, after s4, 2s
    P9 :s6, after s5, 3s
    P5 :s7, after s6, 5s
    P10 :s8, after s7, 4s
    P7 :s9, after s8, 7s
    P2 :s10, after s9, 3s
```

#### 5.5 Priority Scheduling with Aging (`AGING_THRESHOLD = 5`)
```mermaid
---
displayMode: compact
---
gantt
    title Priority Scheduling with Aging
    dateFormat X
    axisFormat %s
    todayMarker off
    section CPU
    P1 :s0, 0, 4s
    section Idle
    IDLE :crit, s1, after s0, 1s
    section CPU
    P3 :s2, after s1, 6s
    P4 :s3, after s2, 2s
    P6 :s4, after s3, 4s
    P8 :s5, after s4, 2s
    P5 :s6, after s5, 5s
    P9 :s7, after s6, 3s
    P2 :s8, after s7, 3s
    P10 :s9, after s8, 4s
    P7 :s10, after s9, 7s
```

### Analysis
- **SJF (Non-Preemptive)** achieved the lowest Average Waiting Time (`6.00`) and Average Turnaround Time (`10.00`), confirming the textbook optimality result (*OSC 10e* §5.3.2) for minimizing average waiting time by dispatching short jobs (`P4`, `P8`, `P9`) ahead of longer bursts (`P3`, `P7`).
- **Priority Scheduling** delayed low-priority `P2` (`PR = 5`, `AT = 5`) until the very end of the schedule (`CT = 41`, `WT = 33`), illustrating the starvation problem (*OSC 10e* §5.3.3).
- **Priority Scheduling with Aging (`W = 5`)** gradually promoted `P2`'s effective priority from `5` down to `1` by `t = 27`, dispatching `P2` ahead of `P10` and `P7` (`CT = 30`, `WT = 22`, a 33.3% wait-time reduction for `P2`) while also lowering overall Average Waiting Time from `7.90` to `7.60`.
- **FCFS** suffered moderate convoy effects (`Avg WT = 8.80`) behind longer bursts (`P3`, `P7`).
- **Round Robin (`q = 3`)** traded higher Average Waiting Time (`10.50`) and Turnaround Time (`14.50`) for bounded response time and fair CPU sharing across all ready processes.
- **Throughput** remained identical (`10 / 41 = 0.2439` processes/unit time) across all five algorithms because total CPU work (`40` units) and the mandatory early idle gap (`[4, 5]`) are invariant across work-conserving schedules.

---

## 6. Sample Output & Screenshots (Kali Linux Rolling)

All outputs below were captured verbatim inside the `kalilinux/kali-rolling` minimal Docker container (`gcc (Debian 16.2.0-5) 16.2.0`).

### Figure 6.1 — Input Phase & Menu Selection (Kali Linux)
```text
============================================================
   Multi-Algorithm CPU Scheduler (CPEOPS Endterm Project 1)
   Conventions: Operating System Concepts, 10th Ed. (Ch. 5)
   Priority: lower integer = higher urgency (0 = highest)
============================================================

Enter parameters for 10 processes:

--- Process 1 of 10 ---
  Process ID (positive integer): 1
  Arrival Time (>= 0):           0
  Burst Time (> 0):              4
  Priority (>= 0, lower=higher): 3
... (Processes 2 through 10 entered with validated parameters) ...

============================================================
 Select Scheduling Algorithm:
   1. First Come First Serve (FCFS)
   2. Shortest Job First (SJF - Non-Preemptive)
   3. Round Robin (RR)
   4. Priority CPU Scheduling (Non-Preemptive)
   5. Priority CPU Scheduling with Aging (Threshold = 5)
   6. Run All 5 Algorithms
   0. Exit
============================================================
Enter choice (0-6): 6
Enter Round Robin time quantum (> 0, default 1): 3
```
*Caption: Figure 6.1 — Interactive 10-process input prompts, algorithm menu, and Round Robin time quantum prompt executed in Kali Linux Rolling.*

### Figure 6.2 — Execution Phase (ASCII Gantt Charts & Per-Process Tables)
```text
------------------------------------------------------------
Algorithm: Shortest Job First (SJF - Non-Preemptive)
------------------------------------------------------------

Gantt Chart:
+------+------+------+------+------+------+------+------+------+------+
|  P1  | IDLE |  P2  |  P4  |  P5  |  P6  |  P8  |  P9  | P10  |  P3  |
+------+------+------+------+------+------+------+------+------+------+
0      4      5      8      10     15     19     21     24     28     34

+------+
|  P7  |
+------+
34     41

PID    Arrival  Burst    Compl.   Turnar.  Waiting
----------------------------------------------------
P1     0        4        4        4        0
P2     5        3        8        3        0
P3     5        6        34       29       23
P4     7        2        10       3        1
P5     9        5        15       6        1
P6     11       4        19       8        4
P7     13       7        41       28       21
P8     16       2        21       5        3
P9     18       3        24       6        3
P10    20       4        28       8        4

Summary Metrics:
  Average Waiting Time    : 6.00
  Average Turnaround Time : 10.00
  Throughput              : 0.2439 processes/unit time (Total CT = 41)

------------------------------------------------------------
Algorithm: Priority Scheduling with Aging (Aging Threshold = 5, lower = higher)
------------------------------------------------------------

Gantt Chart:
+------+------+------+------+------+------+------+------+------+------+
|  P1  | IDLE |  P3  |  P4  |  P6  |  P8  |  P5  |  P9  |  P2  | P10  |
+------+------+------+------+------+------+------+------+------+------+
0      4      5      11     13     17     19     24     27     30     34

+------+
|  P7  |
+------+
34     41

PID    Arrival  Burst    Priority Compl.   Turnar.  Waiting
------------------------------------------------------------
P1     0        4        3        4        4        0
P2     5        3        5        30       25       22
P3     5        6        2        11       6        0
P4     7        2        1        13       6        4
P5     9        5        3        24       15       10
P6     11       4        2        17       6        2
P7     13       7        4        41       28       21
P8     16       2        1        19       3        1
P9     18       3        2        27       9        6
P10    20       4        3        34       14       10

Summary Metrics:
  Average Waiting Time    : 7.60
  Average Turnaround Time : 11.60
  Throughput              : 0.2439 processes/unit time (Total CT = 41)
```
*Caption: Figure 6.2 — Sample ASCII Gantt charts (showing explicit `IDLE` gap `[4, 5]` and aligned boundary timestamps) and per-process tabular metrics from `bin/scheduler`.*

### Figure 6.3 — Final Results & Automated Kali Container Verification
```text
==========================================================================
 Algorithmic Comparison Summary
==========================================================================
Algorithm                                      Avg WT    Avg TAT Throughput
--------------------------------------------------------------------------
First Come First Serve (FCFS)                    8.80      12.80     0.2439
Shortest Job First (SJF - Non-Preemptive)        6.00      10.00     0.2439
Round Robin (RR)                                10.50      14.50     0.2439
Priority Scheduling (Non-Preemptive)             7.90      11.90     0.2439
Priority Scheduling with Aging                   7.60      11.60     0.2439
==========================================================================

$ make test-kali
PRETTY_NAME="Kali GNU/Linux Rolling"
gcc (Debian 16.2.0-5) 16.2.0
ALL C11 SCHEDULER UNIT TESTS PASSED (OSC 10e Ch. 5 + 10-process + edge cases).
ALL CLI INPUT VALIDATION & INTEGRATION TESTS PASSED.
Packaged submission archive: bin/process-scheduling-demo.zip
```
*Caption: Figure 6.3 — Final 5-algorithm comparison summary and automated unit + CLI validation test pass inside `kalilinux/kali-rolling`.*

---

## 7. Challenges & Conclusion

### Implementation Challenges
1. **Round Robin Arrival-Before-Requeue Ordering:** When a running process's time quantum expires at the exact timestamp `t` that new processes arrive, enqueuing new arrivals *before* re-appending the preempted process ensures deterministic textbook FIFO fairness and prevents newly arrived processes from being delayed behind the just-preempted job.
2. **ASCII Gantt Timestamp Alignment & Wrapping:** Multi-digit timestamps (e.g., `37`, `41`) and multi-slice Round Robin timelines can easily drift out of alignment. Computing per-cell widths dynamically from both label length and boundary timestamp width—and wrapping rows at 10 segments—kept every timestamp aligned directly beneath its `+` divider.
3. **Robust C11 Input Validation:** Standard `scanf("%d", ...)` leaves invalid tokens in `stdin`, causing infinite loops on non-numeric input. Switching to `fgets()` + `strtol()` with strict trailing-character inspection handled non-numeric input, negative numbers, zero burst times, duplicate PIDs, and empty-line defaults cleanly.
4. **Preventing Starvation Without Unrequested Prompts:** Keeping `AGING_THRESHOLD = 5` as a documented compile-time constant honored the rubric's Round-Robin-only quantum prompt while clearly demonstrating starvation prevention on `P2`.

### Conclusion
Across the 10-process workload, **Non-Preemptive Shortest Job First (SJF)** delivered the best overall performance with an Average Waiting Time of **6.00** and Average Turnaround Time of **10.00**, outperforming FCFS (`8.80`), Priority (`7.90`), Priority with Aging (`7.60`), and Round Robin (`10.50`). When process priorities must be respected, **Priority Scheduling with Aging** proved strictly superior to plain Priority Scheduling—preventing starvation of `P2` (cutting its wait from `33` to `22` units) while simultaneously improving average waiting time (`7.60` vs. `7.90`). All five algorithms were verified against the *Operating System Concepts, 10th Edition* Chapter 5 worked examples and built cleanly with zero warnings under `gcc -std=c11 -Wall -Wextra -Werror` on Kali Linux Rolling.

---

## 8. References & Appendix

### References
1. Silberschatz, A., Galvin, P. B., & Gagne, G. (2018). *Operating System Concepts* (10th ed., Chapter 5: CPU Scheduling, Sections 5.2–5.3). John Wiley & Sons.
2. ISO/IEC 9899:2011 (C11) Programming Language Standard & GNU Compiler Collection (GCC 16.2.0) Manual.
3. Kali Linux Rolling Minimal Docker Image (`kalilinux/kali-rolling`). Offensive Security.
4. Mermaid.js Gantt Diagram Specification (`dateFormat X`, `axisFormat %s`, `displayMode: compact`).

---

### Appendix: Full C11 Source Code

#### `include/scheduler.h`
```c
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stddef.h>

/*
 * Multi-Algorithm CPU Scheduler (CPEOPS Endterm Project 1)
 * Conventions follow Operating System Concepts, 10th Edition
 * (Silberschatz, Galvin, & Gagne, Chapter 5: CPU Scheduling).
 *
 * Locked scheduling rules:
 *   - Lower integer priority = higher urgency (Section 5.3.3).
 *   - Equal-burst (SJF) and equal-priority (Priority/Aging) ties break by FCFS
 *     (arrivalTime ascending, then original input order).
 *   - SJF (Section 5.3.2) and Priority (Section 5.3.3) are non-preemptive.
 *   - Round Robin (Section 5.3.4) uses a circular FIFO ready queue with time
 *     quantum q > 0 (default 1); processes arriving at time t are enqueued
 *     before re-appending a just-preempted process.
 *   - Priority with Aging (Section 5.3.3) decrements effective numeric priority
 *     by 1 (clamped at floor 0) for every AGING_THRESHOLD waiting time units
 *     spent in the ready queue.
 *   - Valid inputs: arrivalTime >= 0, burstTime > 0, quantum > 0.
 */

#define NUM_PROCESSES        10
#define AGING_THRESHOLD      5
#define DEFAULT_TIME_QUANTUM 1
#define GANTT_IDLE_PID       (-1)

typedef struct Process {
    int pid;
    int arrivalTime;
    int burstTime;
    int priority;
    int remainingTime;
    int completionTime;
    int waitingTime;
    int turnaroundTime;
} Process;

typedef struct GanttSegment {
    int pid;       /* Process ID, or GANTT_IDLE_PID (-1) for an idle CPU gap */
    int startTime;
    int endTime;
} GanttSegment;

typedef struct ScheduleResult {
    const char *algorithmName;
    Process *processes;
    int processCount;
    GanttSegment *timeline;
    int timelineCount;
    int timelineCapacity;
    int totalCompletionTime;
    double avgWaitingTime;
    double avgTurnaroundTime;
    double throughput;
} ScheduleResult;

/* Releases heap buffers owned by a ScheduleResult. */
void scheduleResultFree(ScheduleResult *result);

/* Five required CPU scheduling algorithms (each operates on an isolated copy). */
ScheduleResult runFCFS(const Process *input, int count);
ScheduleResult runSJF(const Process *input, int count);
ScheduleResult runRoundRobin(const Process *input, int count, int quantum);
ScheduleResult runPriority(const Process *input, int count);
ScheduleResult runPriorityWithAging(const Process *input, int count);

/* Interactive CLI input helpers (safe line-based parsing with validation). */
int readProcessesInteractive(Process *processes, int count);
int readMenuChoice(void);
int readTimeQuantum(void);

/* Output renderers (ASCII Gantt chart, tabular metrics, Mermaid gantt). */
void renderGanttChart(const ScheduleResult *result);
void renderScheduleResult(const ScheduleResult *result);
void renderComparisonTable(const ScheduleResult *results, int resultCount);
void renderMermaidGantt(const ScheduleResult *result);

#endif /* SCHEDULER_H */
```

#### `src/algorithms.c`
```c
#include "scheduler.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

static ScheduleResult scheduleResultInit(const char *name, const Process *input, int count) {
    ScheduleResult res;
    memset(&res, 0, sizeof(res));
    res.algorithmName = name;
    res.processCount = count;

    if (count <= 0 || input == NULL) {
        return res;
    }

    res.processes = (Process *)malloc((size_t)count * sizeof(Process));
    if (res.processes == NULL) {
        res.processCount = 0;
        return res;
    }

    for (int i = 0; i < count; i++) {
        res.processes[i] = input[i];
        res.processes[i].remainingTime = input[i].burstTime;
        res.processes[i].completionTime = 0;
        res.processes[i].waitingTime = 0;
        res.processes[i].turnaroundTime = 0;
    }

    return res;
}

static void appendSegment(ScheduleResult *res, int pid, int startTime, int endTime) {
    if (res == NULL || endTime <= startTime) {
        return;
    }

    /* Coalesce contiguous segments belonging to the same PID (or IDLE). */
    if (res->timelineCount > 0) {
        GanttSegment *last = &res->timeline[res->timelineCount - 1];
        if (last->pid == pid && last->endTime == startTime) {
            last->endTime = endTime;
            return;
        }
    }

    if (res->timelineCount >= res->timelineCapacity) {
        int newCap = (res->timelineCapacity == 0) ? 32 : res->timelineCapacity * 2;
        GanttSegment *grown = (GanttSegment *)realloc(
            res->timeline, (size_t)newCap * sizeof(GanttSegment));
        if (grown == NULL) {
            return;
        }
        res->timeline = grown;
        res->timelineCapacity = newCap;
    }

    res->timeline[res->timelineCount].pid = pid;
    res->timeline[res->timelineCount].startTime = startTime;
    res->timeline[res->timelineCount].endTime = endTime;
    res->timelineCount++;
}

static void finalizeMetrics(ScheduleResult *res) {
    if (res == NULL || res->processes == NULL || res->processCount <= 0) {
        return;
    }

    long long totalWT = 0;
    long long totalTAT = 0;
    int maxCT = 0;

    for (int i = 0; i < res->processCount; i++) {
        Process *p = &res->processes[i];
        /* Silberschatz 10e Section 5.2 scheduling criteria */
        p->turnaroundTime = p->completionTime - p->arrivalTime;
        p->waitingTime = p->turnaroundTime - p->burstTime;

        totalTAT += p->turnaroundTime;
        totalWT += p->waitingTime;
        if (p->completionTime > maxCT) {
            maxCT = p->completionTime;
        }
    }

    res->totalCompletionTime = maxCT;
    res->avgWaitingTime = (double)totalWT / (double)res->processCount;
    res->avgTurnaroundTime = (double)totalTAT / (double)res->processCount;
    res->throughput = (maxCT > 0)
        ? ((double)res->processCount / (double)maxCT)
        : 0.0;
}

void scheduleResultFree(ScheduleResult *result) {
    if (result == NULL) {
        return;
    }
    free(result->processes);
    free(result->timeline);
    memset(result, 0, sizeof(*result));
}

/*
 * Builds an index permutation sorted by (arrivalTime ASC, originalIndex ASC).
 * Used for deterministic FCFS ordering and Round Robin arrival discovery.
 */
static int *buildArrivalOrder(const Process *procs, int count) {
    int *order = (int *)malloc((size_t)count * sizeof(int));
    if (order == NULL) {
        return NULL;
    }
    for (int i = 0; i < count; i++) {
        order[i] = i;
    }
    /* Insertion sort preserves original order on equal arrival times. */
    for (int i = 1; i < count; i++) {
        int key = order[i];
        int j = i - 1;
        while (j >= 0 && procs[order[j]].arrivalTime > procs[key].arrivalTime) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = key;
    }
    return order;
}

/*
 * 1. First Come First Serve (FCFS) — OSC 10e Section 5.3.1
 * Non-preemptive FIFO by arrivalTime (ties broken by input order).
 * Ignores process priority.
 */
ScheduleResult runFCFS(const Process *input, int count) {
    ScheduleResult res = scheduleResultInit("First Come First Serve (FCFS)", input, count);
    if (res.processes == NULL || count <= 0) {
        return res;
    }

    int *order = buildArrivalOrder(res.processes, count);
    if (order == NULL) {
        return res;
    }

    int currentTime = 0;
    for (int k = 0; k < count; k++) {
        Process *p = &res.processes[order[k]];
        if (currentTime < p->arrivalTime) {
            appendSegment(&res, GANTT_IDLE_PID, currentTime, p->arrivalTime);
            currentTime = p->arrivalTime;
        }
        int start = currentTime;
        currentTime += p->burstTime;
        p->remainingTime = 0;
        p->completionTime = currentTime;
        appendSegment(&res, p->pid, start, currentTime);
    }

    free(order);
    finalizeMetrics(&res);
    return res;
}

/*
 * 2. Shortest Job First (SJF, Non-Preemptive) — OSC 10e Section 5.3.2
 * Selects the arrived unfinished process with the smallest burstTime.
 * Ties broken by FCFS (arrivalTime ASC, then original input index ASC).
 * Ignores process priority.
 */
ScheduleResult runSJF(const Process *input, int count) {
    ScheduleResult res = scheduleResultInit("Shortest Job First (SJF - Non-Preemptive)", input, count);
    if (res.processes == NULL || count <= 0) {
        return res;
    }

    int *done = (int *)calloc((size_t)count, sizeof(int));
    if (done == NULL) {
        return res;
    }

    int currentTime = 0;
    int completed = 0;

    while (completed < count) {
        int chosen = -1;
        for (int i = 0; i < count; i++) {
            if (done[i] || res.processes[i].arrivalTime > currentTime) {
                continue;
            }
            if (chosen == -1) {
                chosen = i;
            } else {
                const Process *cand = &res.processes[i];
                const Process *best = &res.processes[chosen];
                if (cand->burstTime < best->burstTime ||
                    (cand->burstTime == best->burstTime &&
                     cand->arrivalTime < best->arrivalTime)) {
                    chosen = i;
                }
            }
        }

        if (chosen == -1) {
            /* CPU idle: advance clock to earliest arrival among unfinished processes. */
            int nextArrival = INT_MAX;
            for (int i = 0; i < count; i++) {
                if (!done[i] && res.processes[i].arrivalTime < nextArrival) {
                    nextArrival = res.processes[i].arrivalTime;
                }
            }
            appendSegment(&res, GANTT_IDLE_PID, currentTime, nextArrival);
            currentTime = nextArrival;
            continue;
        }

        Process *p = &res.processes[chosen];
        int start = currentTime;
        currentTime += p->burstTime;
        p->remainingTime = 0;
        p->completionTime = currentTime;
        done[chosen] = 1;
        completed++;
        appendSegment(&res, p->pid, start, currentTime);
    }

    free(done);
    finalizeMetrics(&res);
    return res;
}

/*
 * 3. Round Robin (RR) — OSC 10e Section 5.3.4
 * Preemptive circular FIFO ready queue with time quantum q > 0 (default 1).
 * Processes arriving at timestamp t are enqueued before re-appending a
 * just-preempted process. Ignores process priority.
 */
ScheduleResult runRoundRobin(const Process *input, int count, int quantum) {
    if (quantum <= 0) {
        quantum = DEFAULT_TIME_QUANTUM;
    }

    ScheduleResult res = scheduleResultInit("Round Robin (RR)", input, count);
    if (res.processes == NULL || count <= 0) {
        return res;
    }

    int *arrivalOrder = buildArrivalOrder(res.processes, count);
    int queueCap = count + 1;
    int *queue = (int *)malloc((size_t)queueCap * sizeof(int));
    if (arrivalOrder == NULL || queue == NULL) {
        free(arrivalOrder);
        free(queue);
        return res;
    }

    int qHead = 0;
    int qTail = 0;
    int qSize = 0;
    int nextArrivalIdx = 0;
    int currentTime = 0;
    int completed = 0;

    while (completed < count) {
        while (nextArrivalIdx < count &&
               res.processes[arrivalOrder[nextArrivalIdx]].arrivalTime <= currentTime) {
            queue[qTail] = arrivalOrder[nextArrivalIdx];
            qTail = (qTail + 1) % queueCap;
            qSize++;
            nextArrivalIdx++;
        }

        if (qSize == 0) {
            int nextArrival = res.processes[arrivalOrder[nextArrivalIdx]].arrivalTime;
            appendSegment(&res, GANTT_IDLE_PID, currentTime, nextArrival);
            currentTime = nextArrival;
            continue;
        }

        int idx = queue[qHead];
        qHead = (qHead + 1) % queueCap;
        qSize--;

        Process *p = &res.processes[idx];
        int slice = (p->remainingTime < quantum) ? p->remainingTime : quantum;
        int start = currentTime;
        currentTime += slice;
        p->remainingTime -= slice;
        appendSegment(&res, p->pid, start, currentTime);

        /* Enqueue new arrivals up to currentTime before re-queuing preempted process. */
        while (nextArrivalIdx < count &&
               res.processes[arrivalOrder[nextArrivalIdx]].arrivalTime <= currentTime) {
            queue[qTail] = arrivalOrder[nextArrivalIdx];
            qTail = (qTail + 1) % queueCap;
            qSize++;
            nextArrivalIdx++;
        }

        if (p->remainingTime == 0) {
            p->completionTime = currentTime;
            completed++;
        } else {
            queue[qTail] = idx;
            qTail = (qTail + 1) % queueCap;
            qSize++;
        }
    }

    free(arrivalOrder);
    free(queue);
    finalizeMetrics(&res);
    return res;
}

/*
 * 4. Priority CPU Scheduling (Non-Preemptive) — OSC 10e Section 5.3.3
 * Lower integer priority represents higher urgency.
 * Equal-priority ties broken by FCFS (arrivalTime ASC, then input index ASC).
 */
ScheduleResult runPriority(const Process *input, int count) {
    ScheduleResult res = scheduleResultInit("Priority Scheduling (Non-Preemptive)", input, count);
    if (res.processes == NULL || count <= 0) {
        return res;
    }

    int *done = (int *)calloc((size_t)count, sizeof(int));
    if (done == NULL) {
        return res;
    }

    int currentTime = 0;
    int completed = 0;

    while (completed < count) {
        int chosen = -1;
        for (int i = 0; i < count; i++) {
            if (done[i] || res.processes[i].arrivalTime > currentTime) {
                continue;
            }
            if (chosen == -1) {
                chosen = i;
            } else {
                const Process *cand = &res.processes[i];
                const Process *best = &res.processes[chosen];
                if (cand->priority < best->priority ||
                    (cand->priority == best->priority &&
                     cand->arrivalTime < best->arrivalTime)) {
                    chosen = i;
                }
            }
        }

        if (chosen == -1) {
            int nextArrival = INT_MAX;
            for (int i = 0; i < count; i++) {
                if (!done[i] && res.processes[i].arrivalTime < nextArrival) {
                    nextArrival = res.processes[i].arrivalTime;
                }
            }
            appendSegment(&res, GANTT_IDLE_PID, currentTime, nextArrival);
            currentTime = nextArrival;
            continue;
        }

        Process *p = &res.processes[chosen];
        int start = currentTime;
        currentTime += p->burstTime;
        p->remainingTime = 0;
        p->completionTime = currentTime;
        done[chosen] = 1;
        completed++;
        appendSegment(&res, p->pid, start, currentTime);
    }

    free(done);
    finalizeMetrics(&res);
    return res;
}

/*
 * Computes the aged effective priority of a waiting process at currentTime:
 *   effectivePriority = max(0, basePriority - (waitTime / AGING_THRESHOLD))
 */
static int computeEffectivePriority(const Process *p, int currentTime) {
    int waited = currentTime - p->arrivalTime;
    if (waited < 0) {
        waited = 0;
    }
    int boost = waited / AGING_THRESHOLD;
    int eff = p->priority - boost;
    return (eff < 0) ? 0 : eff;
}

/*
 * 5. Priority CPU Scheduling with Aging — OSC 10e Section 5.3.3
 * Prevents starvation (indefinite blocking) by decrementing a waiting process's
 * effective numeric priority by 1 (clamped at 0) for every AGING_THRESHOLD
 * time units spent waiting in the ready queue.
 * Ties broken by base priority ASC, then FCFS (arrivalTime ASC, input index ASC).
 */
ScheduleResult runPriorityWithAging(const Process *input, int count) {
    ScheduleResult res = scheduleResultInit(
        "Priority Scheduling with Aging", input, count);
    if (res.processes == NULL || count <= 0) {
        return res;
    }

    int *done = (int *)calloc((size_t)count, sizeof(int));
    if (done == NULL) {
        return res;
    }

    int currentTime = 0;
    int completed = 0;

    while (completed < count) {
        int chosen = -1;
        int chosenEff = INT_MAX;

        for (int i = 0; i < count; i++) {
            if (done[i] || res.processes[i].arrivalTime > currentTime) {
                continue;
            }
            int eff = computeEffectivePriority(&res.processes[i], currentTime);
            if (chosen == -1) {
                chosen = i;
                chosenEff = eff;
            } else {
                const Process *cand = &res.processes[i];
                const Process *best = &res.processes[chosen];
                if (eff < chosenEff ||
                    (eff == chosenEff && cand->priority < best->priority) ||
                    (eff == chosenEff && cand->priority == best->priority &&
                     cand->arrivalTime < best->arrivalTime)) {
                    chosen = i;
                    chosenEff = eff;
                }
            }
        }

        if (chosen == -1) {
            int nextArrival = INT_MAX;
            for (int i = 0; i < count; i++) {
                if (!done[i] && res.processes[i].arrivalTime < nextArrival) {
                    nextArrival = res.processes[i].arrivalTime;
                }
            }
            appendSegment(&res, GANTT_IDLE_PID, currentTime, nextArrival);
            currentTime = nextArrival;
            continue;
        }

        Process *p = &res.processes[chosen];
        int start = currentTime;
        currentTime += p->burstTime;
        p->remainingTime = 0;
        p->completionTime = currentTime;
        done[chosen] = 1;
        completed++;
        appendSegment(&res, p->pid, start, currentTime);
    }

    free(done);
    finalizeMetrics(&res);
    return res;
}
```

#### `src/cli.c`
```c
#include "scheduler.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Reads a line from stdin and parses a single strict integer within [minVal, maxVal].
 * If allowDefault is non-zero and the user presses Enter on an empty line,
 * stores defaultVal and returns 1. Returns 0 on EOF.
 */
static int readValidatedInt(
    const char *prompt,
    int minVal,
    int maxVal,
    int allowDefault,
    int defaultVal,
    int *outValue) {
    char buf[128];

    for (;;) {
        printf("%s", prompt);
        fflush(stdout);

        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            return 0; /* EOF */
        }

        /* Discard remainder of overly long lines. */
        if (strchr(buf, '\n') == NULL && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }
        }

        char *p = buf;
        while (*p != '\0' && isspace((unsigned char)*p)) {
            p++;
        }

        if (*p == '\0') {
            if (allowDefault) {
                *outValue = defaultVal;
                return 1;
            }
            printf("  Invalid input: value cannot be blank. Please enter an integer.\n");
            continue;
        }

        errno = 0;
        char *end = NULL;
        long val = strtol(p, &end, 10);

        while (end != NULL && *end != '\0' && isspace((unsigned char)*end)) {
            end++;
        }

        if (errno == ERANGE || end == p || (end != NULL && *end != '\0') ||
            val < INT_MIN || val > INT_MAX) {
            printf("  Invalid input: please enter a valid integer.\n");
            continue;
        }

        if ((int)val < minVal || (int)val > maxVal) {
            if (maxVal == INT_MAX) {
                printf("  Invalid input: value must be >= %d.\n", minVal);
            } else {
                printf("  Invalid input: value must be between %d and %d.\n", minVal, maxVal);
            }
            continue;
        }

        *outValue = (int)val;
        return 1;
    }
}

static int isDuplicatePid(const Process *processes, int filled, int pid) {
    for (int i = 0; i < filled; i++) {
        if (processes[i].pid == pid) {
            return 1;
        }
    }
    return 0;
}

int readProcessesInteractive(Process *processes, int count) {
    printf("============================================================\n");
    printf("   Multi-Algorithm CPU Scheduler (CPEOPS Endterm Project 1)\n");
    printf("   Conventions: Operating System Concepts, 10th Ed. (Ch. 5)\n");
    printf("   Priority: lower integer = higher urgency (0 = highest)\n");
    printf("============================================================\n\n");
    printf("Enter parameters for %d processes:\n", count);

    for (int i = 0; i < count; i++) {
        Process p;
        memset(&p, 0, sizeof(p));

        printf("\n--- Process %d of %d ---\n", i + 1, count);

        for (;;) {
            if (!readValidatedInt("  Process ID (positive integer): ", 1, INT_MAX, 0, 0, &p.pid)) {
                return 0;
            }
            if (isDuplicatePid(processes, i, p.pid)) {
                printf("  Invalid input: PID P%d was already entered. Choose a unique PID.\n", p.pid);
                continue;
            }
            break;
        }

        if (!readValidatedInt("  Arrival Time (>= 0):           ", 0, INT_MAX, 0, 0, &p.arrivalTime)) {
            return 0;
        }
        if (!readValidatedInt("  Burst Time (> 0):              ", 1, INT_MAX, 0, 0, &p.burstTime)) {
            return 0;
        }
        if (!readValidatedInt("  Priority (>= 0, lower=higher): ", 0, INT_MAX, 0, 0, &p.priority)) {
            return 0;
        }

        p.remainingTime = p.burstTime;
        processes[i] = p;
    }

    return 1;
}

int readMenuChoice(void) {
    int choice = 0;
    printf("\n============================================================\n");
    printf(" Select Scheduling Algorithm:\n");
    printf("   1. First Come First Serve (FCFS)\n");
    printf("   2. Shortest Job First (SJF - Non-Preemptive)\n");
    printf("   3. Round Robin (RR)\n");
    printf("   4. Priority CPU Scheduling (Non-Preemptive)\n");
    printf("   5. Priority CPU Scheduling with Aging (Threshold = %d)\n", AGING_THRESHOLD);
    printf("   6. Run All 5 Algorithms\n");
    printf("   0. Exit\n");
    printf("============================================================\n");

    if (!readValidatedInt("Enter choice (0-6): ", 0, 6, 0, 0, &choice)) {
        return 0; /* Exit gracefully on EOF */
    }
    return choice;
}

int readTimeQuantum(void) {
    int quantum = DEFAULT_TIME_QUANTUM;
    char prompt[96];
    snprintf(
        prompt,
        sizeof(prompt),
        "Enter Round Robin time quantum (> 0, default %d): ",
        DEFAULT_TIME_QUANTUM);

    if (!readValidatedInt(prompt, 1, INT_MAX, 1, DEFAULT_TIME_QUANTUM, &quantum)) {
        return DEFAULT_TIME_QUANTUM;
    }
    return quantum;
}
```

#### `src/render.c`
```c
#include "scheduler.h"

#include <stdio.h>
#include <string.h>

#define MAX_SEGMENTS_PER_ROW 10

static void formatSegmentLabel(int pid, char *buf, size_t bufSize) {
    if (pid == GANTT_IDLE_PID) {
        snprintf(buf, bufSize, "IDLE");
    } else {
        snprintf(buf, bufSize, "P%d", pid);
    }
}

/*
 * Renders a horizontal ASCII Gantt chart (Silberschatz Ch. 5 style) with
 * boundary timestamps aligned directly beneath each vertical divider.
 * Wraps long timelines (e.g. Round Robin with small quantum) into rows.
 */
void renderGanttChart(const ScheduleResult *result) {
    if (result == NULL || result->timeline == NULL || result->timelineCount <= 0) {
        printf("Gantt Chart: (empty)\n");
        return;
    }

    printf("\nGantt Chart:\n");

    for (int rowStart = 0; rowStart < result->timelineCount; rowStart += MAX_SEGMENTS_PER_ROW) {
        int rowEnd = rowStart + MAX_SEGMENTS_PER_ROW;
        if (rowEnd > result->timelineCount) {
            rowEnd = result->timelineCount;
        }
        int rowCount = rowEnd - rowStart;
        int widths[MAX_SEGMENTS_PER_ROW];
        char labels[MAX_SEGMENTS_PER_ROW][16];

        /* Determine per-cell interior width so label and timestamps never collide. */
        for (int i = 0; i < rowCount; i++) {
            const GanttSegment *seg = &result->timeline[rowStart + i];
            formatSegmentLabel(seg->pid, labels[i], sizeof(labels[i]));

            char tBuf[16];
            snprintf(tBuf, sizeof(tBuf), "%d", seg->endTime);
            int labelLen = (int)strlen(labels[i]);
            int timeLen = (int)strlen(tBuf);
            int w = labelLen + 2; /* 1 space padding each side */
            if (w < timeLen + 2) {
                w = timeLen + 2;
            }
            if (w < 6) {
                w = 6;
            }
            widths[i] = w;
        }

        /* Top border */
        for (int i = 0; i < rowCount; i++) {
            putchar('+');
            for (int c = 0; c < widths[i]; c++) {
                putchar('-');
            }
        }
        printf("+\n");

        /* Process / IDLE labels centered inside each box */
        for (int i = 0; i < rowCount; i++) {
            int labelLen = (int)strlen(labels[i]);
            int leftPad = (widths[i] - labelLen) / 2;
            int rightPad = widths[i] - labelLen - leftPad;
            printf("|%*s%s%*s", leftPad, "", labels[i], rightPad, "");
        }
        printf("|\n");

        /* Bottom border */
        for (int i = 0; i < rowCount; i++) {
            putchar('+');
            for (int c = 0; c < widths[i]; c++) {
                putchar('-');
            }
        }
        printf("+\n");

        /* Aligned boundary timestamps beneath every '+' divider */
        char tStr[16];
        snprintf(tStr, sizeof(tStr), "%d", result->timeline[rowStart].startTime);
        printf("%s", tStr);
        int prevLen = (int)strlen(tStr);

        for (int i = 0; i < rowCount; i++) {
            int step = widths[i] + 1; /* distance to next '+' divider */
            int spaces = step - prevLen;
            if (spaces < 1) {
                spaces = 1;
            }
            snprintf(tStr, sizeof(tStr), "%d", result->timeline[rowStart + i].endTime);
            printf("%*s%s", spaces, "", tStr);
            prevLen = (int)strlen(tStr);
        }
        printf("\n\n");
    }
}

static int algorithmUsesPriority(const char *name) {
    return (name != NULL && strstr(name, "Priority") != NULL);
}

void renderScheduleResult(const ScheduleResult *result) {
    if (result == NULL || result->processes == NULL) {
        return;
    }

    int showPriority = algorithmUsesPriority(result->algorithmName);
    int isAging = (result->algorithmName != NULL &&
                   strstr(result->algorithmName, "Aging") != NULL);

    printf("\n------------------------------------------------------------\n");
    if (isAging) {
        printf("Algorithm: %s (Aging Threshold = %d, lower = higher)\n",
               result->algorithmName, AGING_THRESHOLD);
    } else if (showPriority) {
        printf("Algorithm: %s (lower number = higher priority)\n",
               result->algorithmName);
    } else {
        printf("Algorithm: %s\n", result->algorithmName);
    }
    printf("------------------------------------------------------------\n");

    renderGanttChart(result);

    if (showPriority) {
        printf("%-6s %-8s %-8s %-8s %-8s %-8s %-8s\n",
               "PID", "Arrival", "Burst", "Priority", "Compl.", "Turnar.", "Waiting");
        printf("------------------------------------------------------------\n");
        for (int i = 0; i < result->processCount; i++) {
            const Process *p = &result->processes[i];
            printf("P%-5d %-8d %-8d %-8d %-8d %-8d %-8d\n",
                   p->pid, p->arrivalTime, p->burstTime, p->priority,
                   p->completionTime, p->turnaroundTime, p->waitingTime);
        }
    } else {
        printf("%-6s %-8s %-8s %-8s %-8s %-8s\n",
               "PID", "Arrival", "Burst", "Compl.", "Turnar.", "Waiting");
        printf("----------------------------------------------------\n");
        for (int i = 0; i < result->processCount; i++) {
            const Process *p = &result->processes[i];
            printf("P%-5d %-8d %-8d %-8d %-8d %-8d\n",
                   p->pid, p->arrivalTime, p->burstTime,
                   p->completionTime, p->turnaroundTime, p->waitingTime);
        }
    }

    printf("\nSummary Metrics:\n");
    printf("  Average Waiting Time    : %.2f\n", result->avgWaitingTime);
    printf("  Average Turnaround Time : %.2f\n", result->avgTurnaroundTime);
    printf("  Throughput              : %.4f processes/unit time (Total CT = %d)\n",
           result->throughput, result->totalCompletionTime);
}

void renderComparisonTable(const ScheduleResult *results, int resultCount) {
    if (results == NULL || resultCount <= 0) {
        return;
    }

    printf("\n==========================================================================\n");
    printf(" Algorithmic Comparison Summary\n");
    printf("==========================================================================\n");
    printf("%-42s %10s %10s %10s\n",
           "Algorithm", "Avg WT", "Avg TAT", "Throughput");
    printf("--------------------------------------------------------------------------\n");
    for (int i = 0; i < resultCount; i++) {
        printf("%-42s %10.2f %10.2f %10.4f\n",
               results[i].algorithmName,
               results[i].avgWaitingTime,
               results[i].avgTurnaroundTime,
               results[i].throughput);
    }
    printf("==========================================================================\n");
}

void renderMermaidGantt(const ScheduleResult *result) {
    if (result == NULL || result->timeline == NULL || result->timelineCount <= 0) {
        return;
    }

    printf("```mermaid\n");
    printf("---\n");
    printf("displayMode: compact\n");
    printf("---\n");
    printf("gantt\n");
    printf("    title %s\n", result->algorithmName);
    printf("    dateFormat X\n");
    printf("    axisFormat %%s\n");
    printf("    todayMarker off\n");
    int inIdleSection = -1;
    for (int i = 0; i < result->timelineCount; i++) {
        const GanttSegment *seg = &result->timeline[i];
        int isIdle = (seg->pid == GANTT_IDLE_PID);
        int duration = seg->endTime - seg->startTime;
        char label[16];
        formatSegmentLabel(seg->pid, label, sizeof(label));

        if (isIdle != inIdleSection) {
            printf("    section %s\n", isIdle ? "Idle" : "CPU");
            inIdleSection = isIdle;
        }

        if (i == 0) {
            printf("    %s :%ss%d, %d, %ds\n",
                   label, isIdle ? "crit, " : "", i, seg->startTime, duration);
        } else {
            printf("    %s :%ss%d, after s%d, %ds\n",
                   label, isIdle ? "crit, " : "", i, i - 1, duration);
        }
    }
    printf("```\n");
}
```

#### `src/main.c`
```c
#include "scheduler.h"

#include <stdio.h>
#include <string.h>

static void runAndDisplaySingle(const Process *processes, int count, int choice, int emitMermaid) {
    ScheduleResult res;
    memset(&res, 0, sizeof(res));

    switch (choice) {
        case 1:
            res = runFCFS(processes, count);
            break;
        case 2:
            res = runSJF(processes, count);
            break;
        case 3: {
            int quantum = readTimeQuantum();
            res = runRoundRobin(processes, count, quantum);
            printf("\n(Round Robin Time Quantum = %d)\n", quantum);
            break;
        }
        case 4:
            res = runPriority(processes, count);
            break;
        case 5:
            res = runPriorityWithAging(processes, count);
            break;
        default:
            return;
    }

    renderScheduleResult(&res);
    if (emitMermaid) {
        printf("\n");
        renderMermaidGantt(&res);
    }
    scheduleResultFree(&res);
}

static void runAndDisplayAll(const Process *processes, int count, int emitMermaid) {
    int quantum = readTimeQuantum();
    ScheduleResult results[5];

    results[0] = runFCFS(processes, count);
    results[1] = runSJF(processes, count);
    results[2] = runRoundRobin(processes, count, quantum);
    results[3] = runPriority(processes, count);
    results[4] = runPriorityWithAging(processes, count);

    printf("\n(Round Robin Time Quantum = %d)\n", quantum);
    for (int i = 0; i < 5; i++) {
        renderScheduleResult(&results[i]);
        if (emitMermaid) {
            printf("\n");
            renderMermaidGantt(&results[i]);
        }
    }

    renderComparisonTable(results, 5);

    for (int i = 0; i < 5; i++) {
        scheduleResultFree(&results[i]);
    }
}

int main(int argc, char **argv) {
    int emitMermaid = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--mermaid") == 0) {
            emitMermaid = 1;
        }
    }

    Process processes[NUM_PROCESSES];
    if (!readProcessesInteractive(processes, NUM_PROCESSES)) {
        fprintf(stderr, "\nInput terminated before all %d processes were entered.\n", NUM_PROCESSES);
        return 1;
    }

    for (;;) {
        int choice = readMenuChoice();
        if (choice == 0) {
            printf("Exiting CPU Scheduler.\n");
            break;
        } else if (choice >= 1 && choice <= 5) {
            runAndDisplaySingle(processes, NUM_PROCESSES, choice, emitMermaid);
        } else if (choice == 6) {
            runAndDisplayAll(processes, NUM_PROCESSES, emitMermaid);
        }
    }

    return 0;
}
```
