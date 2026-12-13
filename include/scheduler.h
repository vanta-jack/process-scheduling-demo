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
