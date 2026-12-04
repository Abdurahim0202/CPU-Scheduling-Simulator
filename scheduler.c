#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include "scheduler.h"
#define QUEUE_SIZE 100

/*
 * Circular ready queue. Stores indexes into the processes[] array,
 * not the Process structs themselves.
 *
 * front  next index to remove
 * rear   next index to insert
 * count  how many indexes are currently stored
 *
 * The queue wraps with modulo QUEUE_SIZE, so it holds at most 5
 * processes. enqueue() silently drops a value when the queue is full.
 */
typedef struct {
    int items[QUEUE_SIZE];
    int front;
    int rear;
    int count;
} Queue;

/*
 * SPN (Shortest Process Next), also called non-preemptive SJF.
 *
 * At each decision point, among processes that have already arrived
 * and are not finished, pick the one with the smallest burst_time
 * and run it until it is done. The CPU is never taken away early.
 *
 * Tie-break, in order:
 *   1. smaller burst_time
 *   2. earlier arrival_time
 *   3. smaller pid
 *
 * If nobody is ready, time jumps forward and that gap is recorded
 * as IDLE on the Gantt chart.
 */
SchedulerStats spn(Process processes[], int n) {
    int current_time = 0;
    int completed = 0;
    int selected = -1; 
    int finished[100] = {0}; // 1 once that process has run to completion
    /* Each Gantt slice: which process ran (or -1 for idle), and when. */
    int execution_order[201];
    int execution_start[201];
    int execution_end[201];
    int execution_count = 0;
    double total_turnaround_time = 0;
    double total_waiting_time = 0;
    double total_response_time = 0;
    double total_busy_time = 0;
    double average_turnaround_time = 0;
    double average_waiting_time = 0;
    double average_response_time = 0;

    // Pick the ready process with the shortest total burst.
    while(completed < n){
        selected = -1;  
        for (int i = 0; i < n; i++){
            if (processes[i].arrival_time <= current_time && !finished[i]) {
                if (selected == -1 || processes[i].burst_time < processes[selected].burst_time || 
                    (processes[i].burst_time == processes[selected].burst_time && processes[i].arrival_time < processes[selected].arrival_time) ||
                    (processes[i].burst_time == processes[selected].burst_time && processes[i].arrival_time == processes[selected].arrival_time && 
                    processes[i].pid < processes[selected].pid)) {
                    selected = i;
                }
            }
        }
        if (selected == -1) {
            int idle_start = current_time;
            int process_arrived; 
            /* Nobody is ready. Step the clock until some unfinished process arrives. */
            do {
                current_time++;
                process_arrived = 0; 
                for (int i = 0; i < n; i++) {
                    if (!finished[i] && processes[i].arrival_time <= current_time) {
                        process_arrived = 1; 
                        break;
                    }
                }

            } while (process_arrived == 0);

            execution_order[execution_count] = -1;
            execution_start[execution_count] = idle_start;
            execution_end[execution_count] = current_time;
            execution_count++;

            continue;
        }
        else{
            // Run the whole burst, then record the process's finish and waiting times.
            int start_time = current_time;
            execution_order[execution_count] = selected;
            execution_start[execution_count] = start_time;
            current_time += processes[selected].burst_time;
            execution_end[execution_count] = current_time;
            execution_count++;
            completed++;
            finished[selected] = 1;
            processes[selected].completion_time = current_time;
            processes[selected].turnaround_time = processes[selected].completion_time - processes[selected].arrival_time;
            processes[selected].waiting_time = processes[selected].turnaround_time - processes[selected].burst_time; 
            /* Response equals waiting here, because the process runs only once. */
            processes[selected].response_time = start_time - processes[selected].arrival_time;
            printf("Process %d: Completion Time = %d, Turnaround Time = %d, Waiting Time = %d, Response Time = %d\n", 
                processes[selected].pid, 
                processes[selected].completion_time,
                processes[selected].turnaround_time,    
                processes[selected].waiting_time,
                processes[selected].response_time
            );
        }
    }
    // Add up the finished processes' times before calculating the averages.
    for (int i = 0; i < n; i++) {
        total_turnaround_time += processes[i].turnaround_time;
        total_waiting_time += processes[i].waiting_time;
        total_response_time += processes[i].response_time;
        total_busy_time += processes[i].burst_time;
    }
    average_turnaround_time = total_turnaround_time / n;
    average_waiting_time = total_waiting_time / n;
    average_response_time = total_response_time / n;

    printf("Average Turnaround Time = %.2f\n", average_turnaround_time);
    printf("Average Waiting Time = %.2f\n", average_waiting_time);
    printf("Average Response Time = %.2f\n", average_response_time);

    // Calculate how much of the total time the CPU was busy.
    double cpu_utilization = (total_busy_time / current_time) * 100.0;
    printf("SPN CPU Utilization = %.2f%%\n", cpu_utilization);

    // Calculate how many processes finished per time unit.
    double throughput = (double)completed / current_time;
    printf("SPN Throughput = %.4f processes per time unit\n", throughput);

    printf("\n");

    printf("\nSPN Gantt Chart:\n");

    /* Top row is the process (or IDLE) for each slice. */
    for (int i = 0; i < execution_count; i++) {
        if (execution_order[i] == -1) {
            printf("| IDLE ");
        }
        else {
            printf("| P%d ", processes[execution_order[i]].pid);
        }
    }

    printf("|\n");

    /* Bottom row is the start time of each slice, then the final end time. */
    for (int i = 0; i < execution_count; i++) {
        printf("%d     ", execution_start[i]);
    }

    printf("%d\n", execution_end[execution_count-1]);

    return (SchedulerStats){
        .average_waiting_time = average_waiting_time,
        .average_turnaround_time = average_turnaround_time,
        .average_response_time = average_response_time,
        .cpu_utilization = cpu_utilization,
        .throughput = throughput
    };
}


/*
 * SRT (Shortest Remaining Time), the preemptive version of SPN.
 *
 * Every time unit, look at processes that have arrived and still
 * have remaining_time > 0. Run the one with the least time left
 * for exactly 1 unit, then choose again.
 *
 * Tie-break, in order:
 *   1. smaller remaining_time
 *   2. keep the process that was already running (previous), so a
 *      tie does not cause an extra context switch
 *   3. earlier arrival_time
 *   4. smaller pid
 *
 * selected == -1 means the CPU was idle for that time unit.
 * Consecutive units of the same process are merged into one Gantt slice.
 */
SchedulerStats srt(Process processes[], int n) {
    int current_time = 0;
    int completed = 0;
    int selected = -1;
    int previous = -1;
    int execution_order[300];
    int execution_start[300];
    int execution_end[300];
    int execution_count = 0;
    double total_turnaround_time = 0;
    double total_waiting_time = 0;
    double total_response_time = 0;
    double total_busy_time = 0;
    double average_turnaround_time = 0;
    double average_waiting_time = 0;
    double average_response_time = 0;
    for(int i = 0; i < n; i++){
        processes[i].remaining_time = processes[i].burst_time; 
        processes[i].response_time = -1;
    }

    // Check which ready process has the least work left at each tick.
    while (completed < n) {
        selected = -1;

        for(int i = 0; i < n; i++){
            if(processes[i].arrival_time <= current_time && processes[i].remaining_time > 0 ){
                if(selected == -1 || processes[i].remaining_time < processes[selected].remaining_time){
                    selected = i; 
                }
                /* Same remaining time as the current pick, and this one was running: keep it. */
                else if(i == previous && selected != previous && processes[i].remaining_time == processes[selected].remaining_time){
                    selected = i; 
                }
                /* Neither candidate was running. Fall back to arrival time, then pid. */
                else if(processes[i].remaining_time == processes[selected].remaining_time && i != previous && selected != previous){
                    if(processes[i].arrival_time < processes[selected].arrival_time){
                        selected = i; 
                    }
                    else if(processes[i].arrival_time == processes[selected].arrival_time && processes[i].pid < processes[selected].pid){
                        selected = i; 
                    }
                }
            }
        }
        // Run the selected process for one tick or let the CPU sit idle.
        int interval_start = current_time;
        if(selected != -1){
            /* First time this process reaches the CPU. */
            if(processes[selected].response_time == -1){
                processes[selected].response_time = current_time - processes[selected].arrival_time; 
            }
            processes[selected].remaining_time -= 1;
        }
        current_time += 1; 

        /* Extend the open slice when the same process (or idle) continues. */
        if (execution_count > 0 &&
            execution_order[execution_count - 1] == selected) {
            execution_end[execution_count - 1] = current_time;
        }
        else {
            execution_order[execution_count] = selected;
            execution_start[execution_count] = interval_start;
            execution_end[execution_count] = current_time;
            execution_count++;
        }

        // Record the finish once the selected process has no work left.
        if(selected != -1 && processes[selected].remaining_time == 0){
            completed += 1; 
            processes[selected].completion_time = current_time; 
            processes[selected].turnaround_time = current_time - processes[selected].arrival_time; 
            processes[selected].waiting_time = processes[selected].turnaround_time - processes[selected].burst_time; 
        }
        previous = selected;
    }
    for(int i = 0; i < n; i++){
        total_response_time += processes[i].response_time; 
        total_turnaround_time += processes[i].turnaround_time; 
        total_waiting_time += processes[i].waiting_time; 
        total_busy_time += processes[i].burst_time;
    }
    average_response_time = total_response_time / n; 
    average_turnaround_time = total_turnaround_time / n; 
    average_waiting_time = total_waiting_time / n; 
    printf("\nSRT Average Turnaround Time = %.2f\n", average_turnaround_time);
    printf("SRT Average Waiting Time = %.2f\n", average_waiting_time);
    printf("SRT Average Response Time = %.2f\n", average_response_time);

    // Calculate how much of the total time the CPU was busy.
    double cpu_utilization = (total_busy_time / current_time) * 100.0;
    printf("SRT CPU Utilization = %.2f%%\n", cpu_utilization);

    // Calculate how many processes finished per time unit.
    double throughput = (double)completed / current_time;
    printf("SRT Throughput = %.4f processes per time unit\n", throughput);

    // Print who ran on the top row and the time boundaries below.
    for (int i = 0; i < execution_count; i++) {
        if (execution_order[i] == -1) {
            printf("| IDLE ");
        }
        else {
            printf("| P%d ", processes[execution_order[i]].pid);
        }
    }

    printf("|\n");

    for (int i = 0; i < execution_count; i++) {
        printf("%d     ", execution_start[i]);
    }

    printf("%d\n", execution_end[execution_count-1]);

    return (SchedulerStats){
        .average_waiting_time = average_waiting_time,
        .average_turnaround_time = average_turnaround_time,
        .average_response_time = average_response_time,
        .cpu_utilization = cpu_utilization,
        .throughput = throughput
    };
}

/* Add a process index at the rear. Does nothing if the queue already holds QUEUE_SIZE items. */
void enqueue(Queue *q, int value){
    if(q->count != QUEUE_SIZE){
        q->items[q->rear] = value; 
        q->rear = (q->rear + 1) % QUEUE_SIZE;
        q->count++;
    }
}

/* Remove and return the index at the front. Returns -1 when the queue is empty. */
int dequeue(Queue *q){
    if(q->count != 0){
        int value = q->items[q->front];
        q->front = (q->front + 1) % QUEUE_SIZE;
        q->count--;
        return value;
    }
    return -1;
}

/*
 * Round robin. Each turn a ready process runs for up to `quantum`
 * time units (or until it finishes, if less remains), then goes
 * to the back of the ready queue.
 */

 static void admit_arrivals(Process processes[], int n, int current_time,
    int admitted[], Queue *ready_queue) {
        // Keep checking until everyone who has arrived has joined the line.
        while (true) {
            int selected = -1; // This scan hasn't picked a process yet.
            for(int i = 0; i < n; i++){
                // Check for processes that have arrived and haven't joined before.
                if(processes[i].arrival_time <= current_time && !admitted[i]){
                    // Pick the earliest arrival. Use the smaller PID if they arrived together.
                    if(selected == -1 || processes[i].arrival_time < processes[selected].arrival_time ||
                    (processes[i].arrival_time == processes[selected].arrival_time && processes[i].pid < processes[selected].pid)){
                        selected = i;
                    }
                }
            }
            // Add the process by its array index and mark it as checked in.
            if(selected != -1){
                enqueue(ready_queue, selected);
                printf("Admitted P%d at time %d\n", // temp test print
                    processes[selected].pid, current_time);
                admitted[selected] = 1;
            }
            else{
                break;
            }
        }
}

// One chart entry saves who ran and when that interval started.
typedef struct {
    int pid; // -1 means IDLE.
    int start_time;
} RrInterval;

// Keep track of the saved entries and how much room the chart has.
typedef struct {
    RrInterval *intervals;
    size_t count;    // How many entries we've saved.
    size_t capacity; // How many entries fit right now.
    bool failed;    // Set if the chart runs out of room and can't grow.
} RrChart;

// Declare the chart helper here so Round Robin can call it before its definition below.
static void record_rr_interval(RrChart *chart, int pid, int start_time);

SchedulerStats round_robin(Process processes[], int n, int quantum){
    Queue ready_queue;
    RrChart chart = {0};
    int completed = 0;
    int current_time = 0;

    int admitted[100] = {0}; // 1 once this process has been placed on the ready queue

    double total_turnaround_time = 0;
    double total_waiting_time = 0;
    double total_response_time = 0;
    double total_busy_time = 0;
    double average_turnaround_time = 0;
    double average_waiting_time = 0;
    double average_response_time = 0;

    ready_queue.front = 0;
    ready_queue.rear = 0;
    ready_queue.count = 0;

    for(int i = 0; i < n; i++){
        processes[i].remaining_time = processes[i].burst_time;
        processes[i].response_time = -1;
    }

        while(completed < n){

            // Add new arrivals to the back of the ready queue.
            admit_arrivals(processes, n, current_time, admitted, &ready_queue);

            // If no process is ready, advance one time unit and check for arrivals again.
            if (ready_queue.count == 0){
                record_rr_interval(&chart, -1, current_time);
                printf("CPU idle at time %d\n", current_time); // test print
                current_time ++;
                continue;
            }
            // Take the next process from the front of the ready queue.
            int running = dequeue(&ready_queue);

            printf("Dispatching P%d at time %d\n",
                processes[running].pid, current_time);

            // Use a full quantum unless the process can finish sooner.
            int time_used = quantum;

            if (processes[running].remaining_time < quantum) {
                time_used = processes[running].remaining_time;
            }

            // Record how long the process waited for its first turn.
            if (processes[running].response_time == -1) {
                processes[running].response_time = current_time - processes[running].arrival_time;
            }

            // Record who ran and when this turn started.
            record_rr_interval(&chart, processes[running].pid, current_time);

            // Advance the clock and subtract the work completed this turn.
            processes[running].remaining_time = processes[running].remaining_time - time_used;
            current_time = current_time + time_used;

            // Let new arrivals join before the running process goes back in line.
            admit_arrivals(processes, n, current_time, admitted, &ready_queue);

            // Put unfinished work back in line or record the process's finish.
            if (processes[running].remaining_time > 0) {
                enqueue(&ready_queue, running);
            } else {
                processes[running].completion_time = current_time;
                processes[running].turnaround_time = processes[running].completion_time - processes[running].arrival_time;
                processes[running].waiting_time = processes[running].turnaround_time - processes[running].burst_time;
                completed++;
            }
        }

    // Print each process's results and add its times to the totals.
    printf("\nRound Robin Process Statistics:\n");
    printf("%-12s %10s %10s %10s %10s %10s %10s\n",
           "PID", "AT", "BT", "CT", "TAT", "WT", "RespT");
    for (int i = 0; i < n; i++) {
        printf("P%-11d %10d %10d %10d %10d %10d %10d\n",
               processes[i].pid, processes[i].arrival_time, processes[i].burst_time,
               processes[i].completion_time, processes[i].turnaround_time,
               processes[i].waiting_time, processes[i].response_time);
        total_response_time += processes[i].response_time;
        total_turnaround_time += processes[i].turnaround_time;
        total_waiting_time += processes[i].waiting_time;
        total_busy_time += processes[i].burst_time;
    }

    // print average response, TAT, waiting time
    average_response_time = total_response_time / completed;
    average_turnaround_time = total_turnaround_time / completed;
    average_waiting_time = total_waiting_time / completed;

    printf("\n Round Robin Average Turnaround Time = %.2f\n", average_turnaround_time);
    printf("Round Robin Average Waiting Time = %.2f\n", average_waiting_time);
    printf("Round Robin Average Response Time = %.2f\n", average_response_time);

    // Calculate how many processes finished per time unit.
    double throughput = (double)completed / current_time;
    double cpu_utilization = ((double)total_busy_time / current_time) * 100.0;

    printf("Round Robin Throughput = %.4f processes per time unit\n", throughput);
    printf("Round Robin CPU Utilization = %.2f%%\n", cpu_utilization);

    // Print the Round Robin Gantt chart with processes above their time boundaries.
    printf("\nRound Robin Gantt Chart (quantum = %d):\n", quantum);
    if (chart.failed) {
        printf("Unable to store the Gantt chart.\n");
    } else {
        for (size_t i = 0; i < chart.count; i++) {
            int pid = chart.intervals[i].pid;
            if (pid == -1) {
                printf("| %-11s", "IDLE");
            } else {
                printf("| P%-10d", pid);
            }
        }
        printf("|\n");

        // Bottom row shows the interval boundaries.
        for (size_t i = 0; i < chart.count; i++) {
            printf("%-13d", chart.intervals[i].start_time);
        }
        printf("%d\n", current_time);
    }
    free(chart.intervals);

    return (SchedulerStats){
        .average_waiting_time = average_waiting_time,
        .average_turnaround_time = average_turnaround_time,
        .average_response_time = average_response_time,
        .cpu_utilization = cpu_utilization,
        .throughput = throughput
    };
}

// Record a new start time when the CPU switches processes or goes idle.
static void record_rr_interval(RrChart *chart, int pid, int start_time){
    // The previous interval continues if the CPU is doing the same thing.
    if (chart->failed ||
        (chart->count > 0 && chart->intervals[chart->count - 1].pid == pid)) {
        return;
    }

    // Grow the chart when it runs out of room.
    if (chart->count == chart->capacity) {
        if (chart->capacity > SIZE_MAX / sizeof(RrInterval) / 2) {
            chart->failed = true;
            return;
        }
        size_t capacity = chart->capacity == 0 ? 16 : chart->capacity * 2;
        RrInterval *intervals = realloc(chart->intervals, capacity * sizeof(*intervals));
        if (intervals == NULL) {
            chart->failed = true;
            return;
        }
        chart->intervals = intervals;
        chart->capacity = capacity;
    }

    chart->intervals[chart->count] = (RrInterval){pid, start_time};
    chart->count++;
}
