#include "scheduler.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int g_failures = 0;

#define ASSERT_INT_EQ(actual, expected, msg)                                       \
    do {                                                                           \
        int _a = (actual);                                                         \
        int _e = (expected);                                                       \
        if (_a != _e) {                                                            \
            fprintf(stderr, "FAIL [%s:%d] %s: got %d, expected %d\n",              \
                    __FILE__, __LINE__, (msg), _a, _e);                            \
            g_failures++;                                                          \
        }                                                                          \
    } while (0)

#define ASSERT_DOUBLE_NEAR(actual, expected, eps, msg)                             \
    do {                                                                           \
        double _a = (actual);                                                      \
        double _e = (expected);                                                    \
        if (fabs(_a - _e) > (eps)) {                                               \
            fprintf(stderr, "FAIL [%s:%d] %s: got %.6f, expected %.6f\n",          \
                    __FILE__, __LINE__, (msg), _a, _e);                            \
            g_failures++;                                                          \
        }                                                                          \
    } while (0)

static Process makeProc(int pid, int at, int bt, int pr) {
    Process p = {0};
    p.pid = pid;
    p.arrivalTime = at;
    p.burstTime = bt;
    p.priority = pr;
    p.remainingTime = bt;
    return p;
}

/* OSC 10e Section 5.3.1 — FCFS worked example */
static void test_osc10e_fcfs(void) {
    Process input[3] = {
        makeProc(1, 0, 24, 0),
        makeProc(2, 0, 3, 0),
        makeProc(3, 0, 3, 0)
    };
    ScheduleResult res = runFCFS(input, 3);
    ASSERT_INT_EQ(res.processes[0].waitingTime, 0, "FCFS P1 WT");
    ASSERT_INT_EQ(res.processes[1].waitingTime, 24, "FCFS P2 WT");
    ASSERT_INT_EQ(res.processes[2].waitingTime, 27, "FCFS P3 WT");
    ASSERT_DOUBLE_NEAR(res.avgWaitingTime, 17.0, 1e-6, "FCFS Avg WT");
    ASSERT_DOUBLE_NEAR(res.avgTurnaroundTime, 27.0, 1e-6, "FCFS Avg TAT");
    ASSERT_DOUBLE_NEAR(res.throughput, 3.0 / 30.0, 1e-6, "FCFS Throughput");
    ASSERT_INT_EQ(res.timelineCount, 3, "FCFS timeline count");
    ASSERT_INT_EQ(res.timeline[0].pid, 1, "FCFS seg 0 pid");
    ASSERT_INT_EQ(res.timeline[2].endTime, 30, "FCFS end time");
    scheduleResultFree(&res);
}

/* OSC 10e Section 5.3.2 — Non-preemptive SJF worked example */
static void test_osc10e_sjf(void) {
    Process input[4] = {
        makeProc(1, 0, 6, 0),
        makeProc(2, 0, 8, 0),
        makeProc(3, 0, 7, 0),
        makeProc(4, 0, 3, 0)
    };
    ScheduleResult res = runSJF(input, 4);
    /* Order: P4(0-3), P1(3-9), P3(9-16), P2(16-24) */
    ASSERT_INT_EQ(res.processes[0].waitingTime, 3, "SJF P1 WT");
    ASSERT_INT_EQ(res.processes[1].waitingTime, 16, "SJF P2 WT");
    ASSERT_INT_EQ(res.processes[2].waitingTime, 9, "SJF P3 WT");
    ASSERT_INT_EQ(res.processes[3].waitingTime, 0, "SJF P4 WT");
    ASSERT_DOUBLE_NEAR(res.avgWaitingTime, 7.0, 1e-6, "SJF Avg WT");
    ASSERT_DOUBLE_NEAR(res.avgTurnaroundTime, 13.0, 1e-6, "SJF Avg TAT");
    ASSERT_DOUBLE_NEAR(res.throughput, 4.0 / 24.0, 1e-6, "SJF Throughput");
    ASSERT_INT_EQ(res.timeline[0].pid, 4, "SJF first is P4");
    ASSERT_INT_EQ(res.timeline[1].pid, 1, "SJF second is P1");
    ASSERT_INT_EQ(res.timeline[2].pid, 3, "SJF third is P3");
    ASSERT_INT_EQ(res.timeline[3].pid, 2, "SJF fourth is P2");
    scheduleResultFree(&res);
}

/* OSC 10e Section 5.3.3 — Non-preemptive Priority worked example */
static void test_osc10e_priority(void) {
    Process input[5] = {
        makeProc(1, 0, 10, 3),
        makeProc(2, 0, 1, 1),
        makeProc(3, 0, 2, 4),
        makeProc(4, 0, 1, 5),
        makeProc(5, 0, 5, 2)
    };
    ScheduleResult res = runPriority(input, 5);
    /* Order: P2(0-1), P5(1-6), P1(6-16), P3(16-18), P4(18-19) */
    ASSERT_INT_EQ(res.processes[0].waitingTime, 6, "Priority P1 WT");
    ASSERT_INT_EQ(res.processes[1].waitingTime, 0, "Priority P2 WT");
    ASSERT_INT_EQ(res.processes[2].waitingTime, 16, "Priority P3 WT");
    ASSERT_INT_EQ(res.processes[3].waitingTime, 18, "Priority P4 WT");
    ASSERT_INT_EQ(res.processes[4].waitingTime, 1, "Priority P5 WT");
    ASSERT_DOUBLE_NEAR(res.avgWaitingTime, 8.2, 1e-6, "Priority Avg WT");
    ASSERT_DOUBLE_NEAR(res.avgTurnaroundTime, 12.0, 1e-6, "Priority Avg TAT");
    ASSERT_DOUBLE_NEAR(res.throughput, 5.0 / 19.0, 1e-6, "Priority Throughput");
    scheduleResultFree(&res);
}

/* OSC 10e Section 5.3.4 — Round Robin (q = 4) worked example */
static void test_osc10e_round_robin(void) {
    Process input[3] = {
        makeProc(1, 0, 24, 0),
        makeProc(2, 0, 3, 0),
        makeProc(3, 0, 3, 0)
    };
    ScheduleResult res = runRoundRobin(input, 3, 4);
    /* Timeline: P1(0-4), P2(4-7), P3(7-10), P1(10-30) */
    ASSERT_INT_EQ(res.processes[0].waitingTime, 6, "RR P1 WT");
    ASSERT_INT_EQ(res.processes[1].waitingTime, 4, "RR P2 WT");
    ASSERT_INT_EQ(res.processes[2].waitingTime, 7, "RR P3 WT");
    ASSERT_DOUBLE_NEAR(res.avgWaitingTime, 17.0 / 3.0, 1e-6, "RR Avg WT");
    ASSERT_DOUBLE_NEAR(res.avgTurnaroundTime, 47.0 / 3.0, 1e-6, "RR Avg TAT");
    ASSERT_DOUBLE_NEAR(res.throughput, 3.0 / 30.0, 1e-6, "RR Throughput");
    ASSERT_INT_EQ(res.timelineCount, 4, "RR coalesced timeline count");
    ASSERT_INT_EQ(res.timeline[0].pid, 1, "RR seg 0 pid");
    ASSERT_INT_EQ(res.timeline[1].pid, 2, "RR seg 1 pid");
    ASSERT_INT_EQ(res.timeline[2].pid, 3, "RR seg 2 pid");
    ASSERT_INT_EQ(res.timeline[3].pid, 1, "RR seg 3 pid");
    ASSERT_INT_EQ(res.timeline[3].endTime, 30, "RR seg 3 end");
    scheduleResultFree(&res);
}

/* Idle gaps (initial and mid-run) across all 5 algorithms */
static void test_idle_gaps(void) {
    Process input[2] = {
        makeProc(1, 3, 2, 2),
        makeProc(2, 10, 4, 1)
    };

    ScheduleResult r1 = runFCFS(input, 2);
    ScheduleResult r2 = runSJF(input, 2);
    ScheduleResult r3 = runRoundRobin(input, 2, 2);
    ScheduleResult r4 = runPriority(input, 2);
    ScheduleResult r5 = runPriorityWithAging(input, 2);

    ScheduleResult all[5] = {r1, r2, r3, r4, r5};
    for (int i = 0; i < 5; i++) {
        ASSERT_INT_EQ(all[i].timelineCount, 4, "Idle timeline count");
        ASSERT_INT_EQ(all[i].timeline[0].pid, GANTT_IDLE_PID, "Initial IDLE");
        ASSERT_INT_EQ(all[i].timeline[0].startTime, 0, "Initial IDLE start");
        ASSERT_INT_EQ(all[i].timeline[0].endTime, 3, "Initial IDLE end");
        ASSERT_INT_EQ(all[i].timeline[1].pid, 1, "P1 segment");
        ASSERT_INT_EQ(all[i].timeline[2].pid, GANTT_IDLE_PID, "Mid IDLE");
        ASSERT_INT_EQ(all[i].timeline[2].startTime, 5, "Mid IDLE start");
        ASSERT_INT_EQ(all[i].timeline[2].endTime, 10, "Mid IDLE end");
        ASSERT_INT_EQ(all[i].timeline[3].pid, 2, "P2 segment");
        ASSERT_INT_EQ(all[i].totalCompletionTime, 14, "Total CT");
        scheduleResultFree(&all[i]);
    }
}

/* Priority ignored by FCFS, SJF, RR */
static void test_priority_ignored_for_non_priority(void) {
    Process a[3] = {
        makeProc(1, 0, 5, 1),
        makeProc(2, 1, 3, 9),
        makeProc(3, 2, 2, 5)
    };
    Process b[3] = {
        makeProc(1, 0, 5, 99),
        makeProc(2, 1, 3, 0),
        makeProc(3, 2, 2, 42)
    };

    ScheduleResult fa = runFCFS(a, 3), fb = runFCFS(b, 3);
    ScheduleResult sa = runSJF(a, 3), sb = runSJF(b, 3);
    ScheduleResult ra = runRoundRobin(a, 3, 2), rb = runRoundRobin(b, 3, 2);

    ASSERT_DOUBLE_NEAR(fa.avgWaitingTime, fb.avgWaitingTime, 1e-9, "FCFS ignores priority");
    ASSERT_DOUBLE_NEAR(sa.avgWaitingTime, sb.avgWaitingTime, 1e-9, "SJF ignores priority");
    ASSERT_DOUBLE_NEAR(ra.avgWaitingTime, rb.avgWaitingTime, 1e-9, "RR ignores priority");

    scheduleResultFree(&fa);
    scheduleResultFree(&fb);
    scheduleResultFree(&sa);
    scheduleResultFree(&sb);
    scheduleResultFree(&ra);
    scheduleResultFree(&rb);
}

/* 10-process reference workload: verifies IDLE gap, starvation prevention, and invariants */
static void test_ten_process_workload(void) {
    Process workload[NUM_PROCESSES] = {
        makeProc(1,  0, 4, 3),
        makeProc(2,  5, 3, 5), /* Low-priority early arrival: starved in Priority, rescued by Aging */
        makeProc(3,  5, 6, 2),
        makeProc(4,  7, 2, 1),
        makeProc(5,  9, 5, 3),
        makeProc(6, 11, 4, 2),
        makeProc(7, 13, 7, 4),
        makeProc(8, 16, 2, 1),
        makeProc(9, 18, 3, 2),
        makeProc(10, 20, 4, 3)
    };

    ScheduleResult fcfs = runFCFS(workload, NUM_PROCESSES);
    ScheduleResult sjf  = runSJF(workload, NUM_PROCESSES);
    ScheduleResult rr1  = runRoundRobin(workload, NUM_PROCESSES, 1);
    ScheduleResult rr3  = runRoundRobin(workload, NUM_PROCESSES, 3);
    ScheduleResult prio = runPriority(workload, NUM_PROCESSES);
    ScheduleResult age  = runPriorityWithAging(workload, NUM_PROCESSES);

    /* All 5 algorithms should finish at totalCompletionTime = 41 (1 idle unit + 40 total burst). */
    ASSERT_INT_EQ(fcfs.totalCompletionTime, 41, "10-proc FCFS total CT");
    ASSERT_INT_EQ(sjf.totalCompletionTime, 41, "10-proc SJF total CT");
    ASSERT_INT_EQ(rr1.totalCompletionTime, 41, "10-proc RR(q=1) total CT");
    ASSERT_INT_EQ(rr3.totalCompletionTime, 41, "10-proc RR(q=3) total CT");
    ASSERT_INT_EQ(prio.totalCompletionTime, 41, "10-proc Priority total CT");
    ASSERT_INT_EQ(age.totalCompletionTime, 41, "10-proc Aging total CT");

    /* Explicit IDLE gap [4, 5] must appear as segment 1 in all schedules. */
    ASSERT_INT_EQ(fcfs.timeline[1].pid, GANTT_IDLE_PID, "10-proc FCFS idle gap");
    ASSERT_INT_EQ(prio.timeline[1].pid, GANTT_IDLE_PID, "10-proc Priority idle gap");
    ASSERT_INT_EQ(age.timeline[1].pid, GANTT_IDLE_PID, "10-proc Aging idle gap");

    /* Aging must prevent starvation of P2 compared to plain Priority. */
    ASSERT_INT_EQ(prio.processes[1].completionTime, 41, "Plain Priority P2 runs last");
    ASSERT_INT_EQ(prio.processes[1].waitingTime, 33, "Plain Priority P2 WT = 33");
    ASSERT_INT_EQ(age.processes[1].completionTime, 30, "Aging rescues P2 to CT = 30");
    ASSERT_INT_EQ(age.processes[1].waitingTime, 22, "Aging reduces P2 WT to 22");

    /* SJF should achieve strictly lower Avg WT than FCFS on this mixed-burst workload. */
    if (!(sjf.avgWaitingTime < fcfs.avgWaitingTime)) {
        fprintf(stderr, "FAIL: expected SJF Avg WT (%.2f) < FCFS Avg WT (%.2f)\n",
                sjf.avgWaitingTime, fcfs.avgWaitingTime);
        g_failures++;
    }

    scheduleResultFree(&fcfs);
    scheduleResultFree(&sjf);
    scheduleResultFree(&rr1);
    scheduleResultFree(&rr3);
    scheduleResultFree(&prio);
    scheduleResultFree(&age);
}

int main(void) {
    test_osc10e_fcfs();
    test_osc10e_sjf();
    test_osc10e_priority();
    test_osc10e_round_robin();
    test_idle_gaps();
    test_priority_ignored_for_non_priority();
    test_ten_process_workload();

    if (g_failures > 0) {
        fprintf(stderr, "\nTEST SUITE FAILED (%d assertion failure(s)).\n", g_failures);
        return 1;
    }

    printf("ALL C11 SCHEDULER UNIT TESTS PASSED (OSC 10e Ch. 5 + 10-process + edge cases).\n");
    return 0;
}
