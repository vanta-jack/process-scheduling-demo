# Multi-Algorithm CPU Scheduler

| Field | Details |
| --- | --- |
| **Project Title** | Multi-Algorithm CPU Scheduler |
| **Course Name & Code** | Operating Systems — CPEOPS 303 (1st Semester, A.Y. 2026–2027) |
| **Project** | Endterm Project 1 |
| **Members** | Aquino, Marianne<br>Baritos, Ashley Kate<br>De La Cruz, Earl Justine<br>Encabo, Justin Jacob<br>Lapinozo, Ashley Marie<br>Nombres, Yezeah Angel |
| **Submission Date** | December 18, 2026 |
| **Repository** | `https://github.com/vanta-jack/process-scheduling-demo` |

---

## Project Overview

### Objective
This project implements a modular C11 command-line CPU scheduling simulator that accepts 10 process IDs with arrival time, burst time, and priority number; executes five classical CPU scheduling algorithms individually or all at once on the same dataset; renders a horizontal Gantt chart for each schedule; and computes per-process and aggregate scheduling metrics (Average Waiting Time, Average Turnaround Time, and Throughput).

### Language & Tools
- **Language Standard:** C11 (`gcc -std=c11 -Wall -Wextra -Werror`, standard C library only)
- **Build System:** GNU Make (`Makefile`)
- **Target Environment:** Kali Linux (`gcc`, `make`, `zip`; portable across standard Kali Linux installations, including VirtualBox VMs)
- **Textbook Reference:** *Operating System Concepts, 10th Edition* (Silberschatz, Galvin, & Gagne, 2018), Chapter 5: CPU Scheduling

### Core Logic
The program collects 10 unique processes (`P1`–`P10`) with validated integer parameters (`arrivalTime >= 0`, `burstTime > 0`, `priority >= 0`). The user selects either a single algorithm (options 1–5) or all 5 algorithms at once (option 6). Priority values are used exclusively by Priority Scheduling and Priority Scheduling with Aging. The Round Robin time quantum `q` (default `1`, must be `> 0`) is prompted only when Round Robin is selected (options 3 or 6). Every algorithm runs on an isolated copy of the 10-process input array so repeated runs remain deterministic.

---

## System Design & Data Structures

### Core Data Structures (`include/scheduler.h`)
- **`Process` (`typedef struct Process`):** Stores the per-process scheduling attributes and computed metrics:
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

![Core data structure definitions from include/scheduler.h](assets/kali_structs_snippet.png)

### Modular Architecture
- `include/scheduler.h` — Shared constants (`NUM_PROCESSES = 10`, `AGING_THRESHOLD = 5`, `DEFAULT_TIME_QUANTUM = 1`), data structures, and function declarations.
- `src/algorithms.c` — Five isolated scheduling functions (`runFCFS`, `runSJF`, `runRoundRobin`, `runPriority`, `runPriorityWithAging`) plus timeline coalescing and metric finalization.
- `src/cli.c` — Line-based input validation (`fgets` + `strtol`), duplicate PID checks, menu selection, and Round Robin quantum prompt.
- `src/render.c` — Horizontal ASCII Gantt chart renderer, per-process metric tables, 5-algorithm comparison summary, and numeric Mermaid `gantt` exporter.
- `src/main.c` — Entry point connecting CLI input, algorithm dispatch, and output rendering.

### Algorithm Flows (*Operating System Concepts, 10th Edition*, Chapter 5)
1. **FCFS (§5.3.1):** Sorts process indices by `(arrivalTime ASC, inputOrder ASC)` via stable insertion sort; dispatches each process non-preemptively to completion, emitting `IDLE` segments whenever `currentTime < arrivalTime`.
2. **SJF — Non-Preemptive (§5.3.2):** At each dispatch point, selects the arrived unfinished process with the smallest `burstTime`, breaking ties by FCFS (`arrivalTime ASC`, then input order). *(The textbook designates the preemptive variant separately as SRTF.)*
3. **Round Robin (§5.3.4):** Maintains a circular FIFO ring buffer (`head`, `tail`, `size`) and time quantum `q`. Each dispatched process runs for `min(remainingTime, q)`. Processes arriving at or before the updated `currentTime` are enqueued **before** re-appending a preempted process to the tail of the ready queue.
4. **Priority Scheduling — Non-Preemptive (§5.3.3):** At each dispatch point, selects the arrived unfinished process with the lowest numeric `priority` (lower integer = higher urgency), breaking ties by FCFS.
5. **Priority Scheduling with Aging (§5.3.3):** Prevents starvation (indefinite blocking) by dynamically improving the priority of waiting processes according to the aging formula below before each dispatch decision.

---

## Implementation Details

### Aging Formula (`#define AGING_THRESHOLD 5`)
The aging threshold is defined as a fixed constant `AGING_THRESHOLD = 5` and displayed in the Priority with Aging output header. At dispatch time `currentTime`, each arrived waiting process receives an effective priority:

```text
waitTime          = currentTime - arrivalTime
effectivePriority = max(0, priority - floor(waitTime / AGING_THRESHOLD))
```

For every 5 time units spent waiting in the ready queue, a process's numeric priority decreases by 1 (clamped at floor `0`, highest urgency), guaranteeing that low-priority processes eventually outrank newly arriving higher-priority processes. Ties break by base `priority`, then FCFS.

### Mathematical Formulas (*OSC 10e* §5.2)
For each process $i \in \{1, \dots, N\}$:
- **Turnaround Time:** $\mathrm{TAT}_i = \mathrm{CT}_i - \mathrm{AT}_i$
- **Waiting Time:** $\mathrm{WT}_i = \mathrm{TAT}_i - \mathrm{BT}_i$
- **Average Waiting Time:** $\overline{\mathrm{WT}} = \dfrac{1}{N} \sum_{i=1}^{N} \mathrm{WT}_i$
- **Average Turnaround Time:** $\overline{\mathrm{TAT}} = \dfrac{1}{N} \sum_{i=1}^{N} \mathrm{TAT}_i$
- **Throughput:** $\mathrm{Throughput} = \dfrac{N}{T_{\text{total}}}$, where $T_{\text{total}} = \max_{1 \le i \le N} \mathrm{CT}_i$

### Gantt Chart Generation Logic
- Each algorithm tracks `currentTime` in a loop and appends a `GanttSegment` for every CPU execution burst or idle gap (`GANTT_IDLE_PID`), coalescing contiguous segments that belong to the same PID.
- `renderGanttChart()` prints horizontal Silberschatz-style boxes (`| P1 | IDLE | P2 |`) with boundary timestamps aligned beneath each vertical `+` divider, wrapping timelines longer than 10 segments onto continuation rows.
- `renderMermaidGantt()` exports the `GanttSegment` array as Mermaid `gantt` blocks configured with `dateFormat X`, `axisFormat %s`, `todayMarker off`, and `displayMode: compact` so numeric CPU time units render without calendar dates.

### Input Validation & Error Handling
All numeric prompts use `fgets()` followed by `strtol()` with strict trailing-character and range validation, preventing `scanf()` buffer-stuck loops. The CLI rejects non-numeric text, blank lines (except when accepting the default RR quantum `1`), duplicate PIDs, negative arrival times, `burstTime <= 0`, and RR `quantum <= 0`.

### Verification & Test Design
To keep scheduling results consistent and reproducible across edits and machines, the project includes a standalone verification suite (`make test`) alongside the interactive CLI:
- **Algorithm & Textbook Conformance (`tests/test_scheduler.c`):** Checks dispatch ordering, FCFS tie-breaking, explicit `IDLE` gap handling, Round Robin arrival-before-requeue ordering, starvation prevention under aging, and exact waiting time, turnaround time, and throughput calculations against *OSC 10e* Chapter 5 worked examples and the 10-process dataset.
- **CLI Robustness (`tests/test_cli_validation.sh`):** Exercises the compiled `bin/scheduler` binary against invalid inputs (non-numeric strings, negative arrival times, zero burst times, duplicate PIDs, and invalid time quanta) to verify that bad input never corrupts simulation state or loops indefinitely.
- **Reproducible Workflow:** Compiling with `-std=c11 -Wall -Wextra -Werror` and running `make test` allows any standard Kali Linux environment to confirm identical build and metric results in a single command.

---

## Algorithmic Comparison

### Reference Workload
This dataset exercises an explicit CPU idle gap (`[4, 5]`), simultaneous arrivals (`P2` and `P3` at `t = 5`), mixed burst lengths (`2` to `7`), and a low-priority early arrival (`P2`, `PR = 5`) that suffers starvation-like delay under plain Priority Scheduling and is rescued under Priority with Aging (`AGING_THRESHOLD = 5`). Round Robin is evaluated with time quantum `q = 3`.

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

### Algorithmic Comparison Summary

| Algorithm | Avg Waiting Time | Avg Turnaround Time | Throughput (proc/unit) |
| --- | ---: | ---: | ---: |
| First Come First Serve (FCFS) | 8.80 | 12.80 | 0.2439 |
| Shortest Job First (SJF - Non-Preemptive) | 6.00 | 10.00 | 0.2439 |
| Round Robin (RR, q = 3) | 10.50 | 14.50 | 0.2439 |
| Priority Scheduling (Non-Preemptive) | 7.90 | 11.90 | 0.2439 |
| Priority Scheduling with Aging (W = 5) | 7.60 | 11.60 | 0.2439 |

![Horizontal bar chart comparing Average Waiting Time and Average Turnaround Time across the five scheduling algorithms](assets/comparison_chart.png)

### Gantt Charts

#### First Come First Serve (FCFS)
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

#### Shortest Job First (SJF — Non-Preemptive)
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

#### Round Robin (RR, q = 3)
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

#### Priority Scheduling (Non-Preemptive)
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

#### Priority Scheduling with Aging (`AGING_THRESHOLD = 5`)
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

## Sample Output & Screenshots

### Scheduler Package Contents & Build
![Workspace listing and C11 build of bin/scheduler](assets/kali_00_workspace_build.png)
*Figure 1 — Project directory layout and strict C11 compilation (`gcc -std=c11 -Wall -Wextra -Werror`) of `bin/scheduler`.*

### Input Phase & Menu Selection
![Interactive input phase for Processes 1 through 7](assets/kali_01a_input_p1_to_p7.png)
*Figure 2 — Interactive input phase showing parameter entry for Processes `P1` through `P7`.*

![Interactive input phase for Processes 8 through 10, algorithm menu, and Round Robin time quantum prompt](assets/kali_01_input_menu.png)
*Figure 3 — Completion of 10-process entry (`P8`–`P10`), algorithm menu selection (`Option 6`), and Round Robin time quantum prompt (`q = 3`).*

### Execution Phase — First Come First Serve (FCFS)
![FCFS ASCII Gantt chart and per-process metric table](assets/kali_02_fcfs_execution.png)
*Figure 4 — Non-preemptive FCFS execution schedule, per-process metrics, and summary averages (`Avg WT = 8.80`, `Avg TAT = 12.80`).*

### Execution Phase — Shortest Job First (SJF)
![SJF ASCII Gantt chart and per-process metric table](assets/kali_02a_sjf_execution.png)
*Figure 5 — Non-preemptive SJF execution schedule, per-process metrics, and optimal waiting time (`Avg WT = 6.00`, `Avg TAT = 10.00`).*

### Execution Phase — Round Robin (RR, `q = 3`)
![Round Robin ASCII Gantt chart and per-process metric table](assets/kali_02_rr_execution.png)
*Figure 6 — Preemptive Round Robin (`q = 3`) execution schedule showing time-sliced preemption and per-process metrics (`Avg WT = 10.50`, `Avg TAT = 14.50`).*

### Execution Phase — Priority Scheduling (Non-Preemptive)
![Priority Scheduling ASCII Gantt chart and per-process metric table](assets/kali_02_priority_execution.png)
*Figure 7 — Non-preemptive Priority Scheduling output showing low-priority `P2` (`PR = 5`) delayed until the end of the schedule (`CT = 41`, `WT = 33`).*

### Execution Phase — Priority Scheduling with Aging (`W = 5`)
![Priority with Aging ASCII Gantt chart and per-process metric table](assets/kali_02b_aging_execution.png)
*Figure 8 — Priority Scheduling with Aging (`W = 5`) output. Aging reduces `P2` waiting time from `33` to `22` units by promoting its effective priority ahead of `P10` and `P7`.*

### Final Results & Verification Suite
Alongside the 5-algorithm comparison summary, running `make test` confirms that the scheduling formulas, edge-case timelines, and CLI input guards pass consistently on the compiled binary.

![Comparison summary and verification test suite pass](assets/kali_03_comparison_summary.png)
*Figure 9 — Five-algorithm comparison summary, clean CLI exit, and passing `make test` unit and CLI validation suite.*

---

## Challenges & Conclusion

### Implementation Challenges
1. **Round Robin Arrival-Before-Requeue Ordering:** When a running process's time quantum expires at the exact timestamp `t` that new processes arrive, enqueuing new arrivals *before* re-appending the preempted process ensures deterministic textbook FIFO fairness and prevents newly arrived processes from being delayed behind the just-preempted job.
2. **Line-Based C11 Input Validation:** Standard `scanf("%d", ...)` leaves invalid tokens in `stdin`, causing infinite loops on non-numeric input. Switching to `fgets()` + `strtol()` with strict trailing-character inspection handles non-numeric input, negative numbers, zero burst times, duplicate PIDs, and empty-line defaults reliably.
3. **Starvation Prevention Without Extra Prompts:** Defining `AGING_THRESHOLD = 5` as a documented compile-time constant keeps the interactive prompt flow focused on the Round Robin time quantum while demonstrating starvation prevention on `P2`.

### Conclusion
Across the 10-process workload, **Non-Preemptive Shortest Job First (SJF)** delivered the best overall performance with an Average Waiting Time of **6.00** and Average Turnaround Time of **10.00**, outperforming FCFS (`8.80`), Priority (`7.90`), Priority with Aging (`7.60`), and Round Robin (`10.50`). When process priorities must be respected, **Priority Scheduling with Aging** proved strictly superior to plain Priority Scheduling, preventing starvation of `P2` (cutting its wait from `33` to `22` units) while simultaneously improving average waiting time (`7.60` vs. `7.90`). All five algorithms were verified against the *Operating System Concepts, 10th Edition* Chapter 5 worked examples and built cleanly with zero warnings under `gcc -std=c11 -Wall -Wextra -Werror` on Kali Linux.

---

## References & Appendix

### References
1. Silberschatz, A., Galvin, P. B., & Gagne, G. (2018). *Operating System Concepts* (10th ed., Chapter 5: CPU Scheduling, Sections 5.2–5.3). John Wiley & Sons.
2. ISO/IEC 9899:2011 (C11) Programming Language Standard & GNU Compiler Collection (GCC) Manual.
3. Kali Linux Documentation. Offensive Security.
4. Mermaid.js Gantt Diagram Specification.

---

### Appendix: C11 Source Code

<!-- APPENDIX_SOURCE_RASTER -->
