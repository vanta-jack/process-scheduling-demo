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
