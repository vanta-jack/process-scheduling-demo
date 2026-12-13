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
