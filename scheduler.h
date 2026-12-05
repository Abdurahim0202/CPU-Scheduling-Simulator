#ifndef SCHEDULER_H
#define SCHEDULER_H

/*
 * One process the schedulers run.
 *
 * pid, arrival_time, and burst_time come from the selected input file.
 * The other fields are filled in while a scheduler runs.
 *
 * remaining_time   CPU time still left. Preemptive algorithms
 *                  (SRT, round robin) shrink this each slice.
 * completion_time  clock value when the process finishes.
 * turnaround_time  completion_time - arrival_time
 *                  (total time the process spends in the system)
 * waiting_time     turnaround_time - burst_time
 *                  (time spent ready, not on the CPU)
 * response_time    time from arrival until the process first
 *                  gets the CPU. -1 means it has not run yet.
 */
typedef struct {
    int pid;
    int arrival_time;
    int burst_time;
    int remaining_time;
    int completion_time;
    int turnaround_time;
    int waiting_time;
    int response_time;
} Process;

/* Overall results from one scheduler run. */
typedef struct {
    double average_waiting_time;
    double average_turnaround_time;
    double average_response_time;
    double cpu_utilization;
    double throughput;
} SchedulerStats;

/* Print one row of results for each process. */
void print_process_statistics(const char *name, const Process processes[], int n);

/* Shortest Process Next: non-preemptive. Once a process starts, it runs to completion. */
SchedulerStats spn(Process processes[], int n);

/* Shortest Remaining Time: preemptive. Re-picks the shortest job every time unit. */
SchedulerStats srt(Process processes[], int n);

/* Round robin: each process runs for at most `quantum` time units, then yields. */

SchedulerStats round_robin(Process processes[], int n, int quantum);

/* Multilevel Feedback Queue: three priority levels with different time quantums. */
SchedulerStats mlfq(Process processes[], int n);

#endif
