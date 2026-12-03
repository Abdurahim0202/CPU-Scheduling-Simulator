#include <stdio.h>
#include <stdbool.h>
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
void spn(Process processes[], int n) {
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
    double average_turnaround_time = 0;
    double average_waiting_time = 0;
    double average_response_time = 0;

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
            /* Non-preemptive: add the whole burst in one slice. */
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
    for (int i = 0; i < n; i++) {
        total_turnaround_time += processes[i].turnaround_time;
        total_waiting_time += processes[i].waiting_time;
        total_response_time += processes[i].response_time;
    }
    average_turnaround_time = total_turnaround_time / n;
    average_waiting_time = total_waiting_time / n;
    average_response_time = total_response_time / n;

    printf("Average Turnaround Time = %.2f\n", average_turnaround_time);
    printf("Average Waiting Time = %.2f\n", average_waiting_time);
    printf("Average Response Time = %.2f\n", average_response_time);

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
void srt(Process processes[], int n) {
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
    double average_turnaround_time = 0;
    double average_waiting_time = 0;
    double average_response_time = 0;
    for(int i = 0; i < n; i++){
        processes[i].remaining_time = processes[i].burst_time; 
        processes[i].response_time = -1;
    }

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
    }
    average_response_time = total_response_time / n; 
    average_turnaround_time = total_turnaround_time / n; 
    average_waiting_time = total_waiting_time / n; 
    printf("\nSRT Average Turnaround Time = %.2f\n", average_turnaround_time);
    printf("SRT Average Waiting Time = %.2f\n", average_waiting_time);
    printf("SRT Average Response Time = %.2f\n", average_response_time);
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
 *
 * What is written so far only admits processes:
 *   a process may enter the queue once (admitted[i]),
 *   and only after its arrival_time,
 *   with ties broken by earlier arrival, then smaller pid.
 *
 * Still needed inside the outer loop, after the admit loop:
 *   - if the queue is empty, advance current_time (idle) until
 *     someone arrives, then admit them
 *   - otherwise dequeue one index and run it for
 *     min(quantum, remaining_time)
 *   - set response_time the first time it runs
 *   - subtract the slice from remaining_time and add it to current_time
 *   - admit anyone who arrived during that slice before re-queueing,
 *     so a new arrival lines up ahead of the process that just ran
 *   - if remaining_time hits 0, record completion / turnaround / waiting
 *     and increment completed; otherwise enqueue the index again
 *   - record each slice for the Gantt chart the same way SPN does
 *   - after the loop, print the three averages
 */
void round_robin(Process processes[], int n, int quantum){
    Queue ready_queue;
    int completed = 0;
    int current_time = 0;
    int admitted[100] = {0}; // 1 once this process has been placed on the ready queue
    double total_turnaround_time = 0;
    double total_waiting_time = 0;
    double total_response_time = 0;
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
        /* Arrival admission loop. */
        while (true) {
            int selected = -1;
            for(int i = 0; i < n; i++){
                if(processes[i].arrival_time <= current_time && !admitted[i]){
                    if(selected == -1 || processes[i].arrival_time < processes[selected].arrival_time || 
                    (processes[i].arrival_time == processes[selected].arrival_time && processes[i].pid < processes[selected].pid)){
                        selected = i;
                    }
                }
            }
            if(selected != -1){
                enqueue(&ready_queue, selected);
                printf("Admitted P%d at time %d\n", // temp test print
                    processes[selected].pid, current_time);
                admitted[selected] = 1; 
            }
            else{
                break; 
            }
        }

        /* CPU dispatch, quantum slice, re-queue, and metrics go here. */
        if (ready_queue.count == 0){
            printf("CPU idle at time %d\n", current_time); // test print
            current_time ++;
            continue;
        } 

            int running = dequeue(&ready_queue);

            printf("Dispatching P%d at time %d\n",
                processes[running].pid, current_time);

            break; // Temporary: stop after first dispatch

        
    }
}
