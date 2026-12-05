#include <stdio.h>
#include <stdbool.h>
#include "scheduler.h"
#define QUEUE_SIZE 100

// Set up one ready queue. It holds process indexes and tracks both ends of the line.
typedef struct {
    int items[QUEUE_SIZE];
    int front;
    int rear;
    int count;
} MLFQQueue;

// Add a process to the back of the line.
void mlfq_enqueue(MLFQQueue *q, int value){
    if(q->count < QUEUE_SIZE){
        q->items[q->rear] = value; 
        q->rear = (q->rear + 1) % QUEUE_SIZE;
        q->count++;
    }
}

// Take the next process from the front of the line.
int mlfq_dequeue(MLFQQueue *q){
    if(q->count > 0){
        int value = q->items[q->front];
        q->front = (q->front + 1) % QUEUE_SIZE;
        q->count--;
        return value;
    }
    return -1; // Queue is empty
}

// Put an interrupted process back at the front of its queue so it can resume later.
void mlfq_enqueue_front(MLFQQueue *q, int value){
    if(q->count < QUEUE_SIZE){
        q->front = (q->front - 1 + QUEUE_SIZE) % QUEUE_SIZE;
        q->items[q->front] = value;
        q->count++;
    }
}

// Save who ran, which queue they ran in, and when the interval started and ended.
typedef struct {
    int pid;
    int level;
    int start_time;
    int end_time;
} MLFQInterval;

// Print one Gantt chart interval with its queue level, or show IDLE.
static void print_mlfq_interval(MLFQInterval interval){
    if(interval.start_time == interval.end_time){
        return;
    }
    if(interval.pid == -1){
        printf("[%d - %d] IDLE\n", interval.start_time, interval.end_time);
    }
    else{
        printf("[%d - %d] P%d (Q%d)\n",
               interval.start_time, interval.end_time, interval.pid, interval.level);
    }
}

static void record_mlfq_interval(MLFQInterval *last, MLFQInterval next){
    // Extend the last interval if the same process is still running in the same queue.
    if(last->end_time == next.start_time && last->pid == next.pid && last->level == next.level){
        last->end_time = next.end_time;
    }
    else{
        // Show the old interval before saving the new one.
        print_mlfq_interval(*last);
        *last = next;
    }
}

SchedulerStats mlfq(Process processes[], int n){
    MLFQQueue queues[3] = {0}; // Three queues for MLFQ
    int current_time = 0;
    int completed = 0;
    int admitted[100] = {0};
    int queue_level[100]; // Assuming a maximum of 100 processes
    int quantums[3] = {2, 4, 8}; // Q0 gets 2 units, Q1 gets 4, and Q2 gets 8.
    int remaining_quantum[100] = {0};
    double total_waiting = 0;
    double total_turnaround = 0;
    double total_response = 0;
    double total_busy_time = 0;
    if (n <= 0 || n > QUEUE_SIZE) {
        printf("Error: Invalid number of processes.\n");
        return (SchedulerStats){0};
    }
    for(int i = 0; i < n; i++){
        processes[i].remaining_time = processes[i].burst_time; 
        processes[i].response_time = -1;
        queue_level[i] = 0; // Initialize queue level for each process
    }
    MLFQInterval last_interval = {0};
    printf("\nMLFQ Gantt Chart:\n");
    while(completed < n){
        int running = -1;
        int level = -1;

        // Put new arrivals in Q0 in arrival order. Use the smaller PID to break ties.
        while (1) {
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
                mlfq_enqueue(&queues[0], selected); // Admit to the highest priority queue
                admitted[selected] = 1;
                remaining_quantum[selected] = quantums[0]; // Initialize remaining quantum for the process
            }
            else{
                break;
            }
        }
        // If all three queues are empty, record idle time until the next arrival.
        if(queues[0].count == 0 && queues[1].count == 0 && queues[2].count == 0){
            int min_arrival = -1;
            for (int i = 0; i < n; i++){
                if(!admitted[i] && processes[i].arrival_time > current_time && (min_arrival == -1 || processes[i].arrival_time < min_arrival)) {
                    min_arrival = processes[i].arrival_time;
                }
            }
            if(min_arrival != -1){
                record_mlfq_interval(&last_interval,
                    (MLFQInterval){-1, -1, current_time, min_arrival});
                current_time = min_arrival; // Jump to the next process arrival time
                continue;
            }
        }
        // Pick from the highest-priority queue that has a process waiting.
        if(queues[0].count == 0 && queues[1].count == 0 && queues[2].count > 0){
            running = mlfq_dequeue(&queues[2]);
            level = 2; // Check Q2
        }
        else if (queues[0].count == 0 && queues[1].count > 0){
            running = mlfq_dequeue(&queues[1]);
            level = 1; // Check Q1
        }
        else if (queues[0].count != 0){
            // check Q0
            running = mlfq_dequeue(&queues[0]);
            level = 0;
        }
        if (running < 0 || running >= n) {
            printf("Error: No valid process selected.\n");
            return (SchedulerStats){0};
        }
        // Run until the process finishes or uses up the time left in its turn.
        int execution_time = (processes[running].remaining_time < remaining_quantum[running]) ? processes[running].remaining_time : remaining_quantum[running];
        // Cut a lower-priority turn short if a new process enters Q0.
        if (level > 0) {
            for (int i = 0; i < n; i++) {
                if (!admitted[i] &&
                    processes[i].arrival_time > current_time &&
                    processes[i].arrival_time < current_time + execution_time) {

                    execution_time =
                        processes[i].arrival_time - current_time;
                }
            }
        }
        if (processes[running].response_time == -1) {
            processes[running].response_time =
            current_time - processes[running].arrival_time;
        }
        // Advance the clock, subtract the work done, and record where the process ran.
        int start_time = current_time;
        current_time += execution_time;
        processes[running].remaining_time -= execution_time;
        remaining_quantum[running] -= execution_time;
        record_mlfq_interval(&last_interval,
            (MLFQInterval){processes[running].pid, level, start_time, current_time});

        // Record the finish if the process has no work left.
        if(processes[running].remaining_time == 0){        
            completed++;
            processes[running].completion_time = current_time;
            processes[running].turnaround_time = processes[running].completion_time - processes[running].arrival_time;
            processes[running].waiting_time = processes[running].turnaround_time - processes[running].burst_time;
        }
        // Move unfinished work down a queue after a full turn. Q2 stays at Q2.
        else if(remaining_quantum[running]==0){
            if(level < 2){
                mlfq_enqueue(&queues[level + 1], running); // Move to the next lower priority queue
                queue_level[running] = level + 1; // Update the queue level for the process

                // The demotion ends this interval. Show it before the queue move.
                print_mlfq_interval(last_interval);
                last_interval.start_time = last_interval.end_time;
                printf("Time %d: P%d moved from Q%d to Q%d\n",
                       current_time, processes[running].pid, level, level + 1);
            }
            else{
                mlfq_enqueue(&queues[level], running); // Stay in the same queue if already in Q2
            }
            remaining_quantum[running] = quantums[queue_level[running]]; // Reset remaining quantum for the process
        }
        else{
            // An interrupted process keeps its unused time and returns to the front.
            mlfq_enqueue_front(&queues[level], running);
        }
    }
    // Finish the chart before printing the per-process results.
    print_mlfq_interval(last_interval);
    print_process_statistics("MLFQ", processes, n);

    // Add up each process's times before calculating the averages.
    for(int i = 0; i < n; i++){
        total_waiting += processes[i].waiting_time;
        total_turnaround += processes[i].turnaround_time;
        total_response += processes[i].response_time;
        total_busy_time += processes[i].burst_time;
    }
    double average_waiting_time = total_waiting / n;
    double average_turnaround_time = total_turnaround / n;
    double average_response_time = total_response / n;
    printf("Average Waiting Time: %.2f\n", average_waiting_time);
    printf("Average Turnaround Time: %.2f\n", average_turnaround_time);
    printf("Average Response Time: %.2f\n", average_response_time);

    // Calculate how much of the total time the CPU was busy.
    double cpu_utilization = (total_busy_time / current_time) * 100.0;
    printf("MLFQ CPU Utilization = %.2f%%\n", cpu_utilization);

    // Calculate how many processes finished per time unit.
    double throughput = (double)completed / current_time;
    printf("MLFQ Throughput = %.4f processes per time unit\n", throughput);

    return (SchedulerStats){
        .average_waiting_time = average_waiting_time,
        .average_turnaround_time = average_turnaround_time,
        .average_response_time = average_response_time,
        .cpu_utilization = cpu_utilization,
        .throughput = throughput
    };
}
