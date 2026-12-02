#include <stdio.h>
#include <stdbool.h>
#include "scheduler.h"
#define QUEUE_SIZE 5

typedef struct {
    int items[QUEUE_SIZE];
    int front;
    int rear;
    int count;
} Queue;

void spn(Process processes[], int n) {
    int current_time = 0;
    int completed = 0;
    int selected = -1; 
    int finished[100] = {0}; // Array to track completed processes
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
            // Advance time until at least one unfinished process arrives.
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
            int start_time = current_time;
            execution_order[execution_count] = selected;
            execution_start[execution_count] = start_time;
            current_time += processes[selected].burst_time;
            execution_end[execution_count] = current_time;
            execution_count++;
            completed++;
            finished[selected] = 1; // Mark the process as completed
            processes[selected].completion_time = current_time;
            processes[selected].turnaround_time = processes[selected].completion_time - processes[selected].arrival_time;
            processes[selected].waiting_time = processes[selected].turnaround_time - processes[selected].burst_time; 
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

        // Find the process with the shortest remaining time
        for(int i = 0; i < n; i++){
            if(processes[i].arrival_time <= current_time && processes[i].remaining_time > 0 ){
                if(selected == -1 || processes[i].remaining_time < processes[selected].remaining_time){
                    selected = i; 
                }
                else if(i == previous && selected != previous && processes[i].remaining_time == processes[selected].remaining_time){
                    selected = i; 
                }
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
        // Execute for one time unit
        if(selected != -1){
            if(processes[selected].response_time == -1){
                processes[selected].response_time = current_time - processes[selected].arrival_time; 
            }
            processes[selected].remaining_time -= 1;
        }
        current_time += 1; 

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

        // Check whether the process finished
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

void enqueue(Queue *q, int value){
    if(q->count != QUEUE_SIZE){
        q->items[q->rear] = value; 
        q->rear = (q->rear + 1) % QUEUE_SIZE;
        q->count++;
    }
}

int dequeue(Queue *q){
    if(q->count != 0){
        int value = q->items[q->front];
        q->front = (q->front + 1) % QUEUE_SIZE;
        q->count--;
        return value;
    }
    return -1;
}

void round_robin(Process processes[], int n, int quantum){
    Queue ready_queue;
    int completed = 0;
    int current_time = 0;
    int admitted[100] = {0}; // Array to track admitted processes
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
        while (true) {
            int selected = -1;
            // Implementation for selecting process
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
                admitted[selected] = 1; 
            }
            else{
                break; 
            }
        }
        
    }
}