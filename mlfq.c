#include <stdio.h>
#include <stdbool.h>
#include "scheduler.h"
#define QUEUE_SIZE 100

typedef struct {
    int items[QUEUE_SIZE];
    int front;
    int rear;
    int count;
} MLFQQueue;

void mlfq_enqueue(MLFQQueue *q, int value){
    if(q->count < QUEUE_SIZE){
        q->items[q->rear] = value; 
        q->rear = (q->rear + 1) % QUEUE_SIZE;
        q->count++;
    }
}

int mlfq_dequeue(MLFQQueue *q){
    if(q->count > 0){
        int value = q->items[q->front];
        q->front = (q->front + 1) % QUEUE_SIZE;
        q->count--;
        return value;
    }
    return -1; // Queue is empty
}

void mlfq_enqueue_front(MLFQQueue *q, int value){
    if(q->count < QUEUE_SIZE){
        q->front = (q->front - 1 + QUEUE_SIZE) % QUEUE_SIZE;
        q->items[q->front] = value;
        q->count++;
    }
}

void mlfq(Process processes[], int n){
    MLFQQueue queues[3] = {0}; // Three queues for MLFQ
    int current_time = 0;
    int completed = 0;
    int admitted[100] = {0};
    int queue_level[100]; // Assuming a maximum of 100 processes
    int quantums[3] = {2, 4, 8}; // Time quantums for each queue
    for(int i = 0; i < n; i++){
        processes[i].remaining_time = processes[i].burst_time; 
        processes[i].response_time = -1;
        queue_level[i] = 0; // Initialize queue level for each process
    }

    while(completed < n){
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
        }
        current_time++; // Increment time to simulate the passage of time
        if(queues[0].count == 0 && queues[1].count == 0 && queues[2].count == 0){
            int min_arrival = -1;
            for (int i = 0; i < n; i++){
                if((processes[i].arrival_time < min_arrival || min_arrival == -1) && !admitted[i]){
                    min_arrival = processes[i].arrival_time;
                }
            }
            current_time = min_arrival;
        }
    }
}