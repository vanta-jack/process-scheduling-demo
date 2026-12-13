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
