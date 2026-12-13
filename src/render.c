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
