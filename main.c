#include <stdio.h>
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "scheduler.h"

#define MAX_QUANTUM 5

// Return -1 at end of input, 0 for an invalid line, or the entered number.
static int read_number(const char *prompt, int maximum){
    char input[128];
    printf("%s", prompt);
    fflush(stdout);

    if(fgets(input, sizeof input, stdin) == NULL){
        return -1;
    }
    if(strchr(input, '\n') == NULL && !feof(stdin)){
        // Discard the rest of a long line before asking again.
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
        return 0;
    }

    // Convert the input to one positive whole number and check for extra text.
    char *end;
    errno = 0;
    long number = strtol(input, &end, 10);
    if(end == input || errno == ERANGE || number < 1 || number > maximum){
        return 0;
    }
    while (isspace((unsigned char)*end)) {
        end++;
    }
    if(*end != '\0'){
        return 0;
    }
    return (int)number;
}

// Ask how much CPU time each Round Robin turn can use.
static int prompt_quantum(void){
    int quantum;
    do {
        quantum = read_number("  Enter the Round Robin time quantum (1-5): ", MAX_QUANTUM);
        if(quantum == 0){
            printf("Invalid quantum. Please enter a number between 1 and %d.\n", MAX_QUANTUM);
        }
    } while (quantum == 0);
    return quantum;
}

/*
 * Reads processes.txt and runs the schedulers selected from the menu.
 *
 * File layout:
 *   first line:  how many processes (1 to 100)
 *   each later line:  pid  arrival_time  burst_time
 *
 * Example (see processes.txt):
 *   4
 *   1 0 12
 *   2 2 7
 *   3 4 3
 *   4 5 1
 */
int main(){
    // Open the input file so we can read the process list.
    FILE *file = fopen("processes.txt", "r");

    if(file == NULL){
        printf("Error opening file.\n");
        return 1;
    }
    printf("File Opened Successfully.\n");

    // Read the first line to see how many processes to expect.
    int count = 0;
    int result; 
    result = fscanf(file, "%d", &count);

    if(result != 1){
        printf("Error reading process count from file.\n");
        fclose(file);
        return 1;
    }

    if(count <= 0 || count > 100){
        printf("Invalid process count: %d. Must be between 1 and 100.\n", count);
        fclose(file);
        return 1;
    }
    
    /* Zero-fill so metric fields start at 0 before a scheduler writes them. */
    Process processes[100] = {0};
    // Read each process's ID, arrival time, and burst time, then check the values.
    for (int i = 0; i < count; i++){
        result = fscanf(file, "%d %d %d", 
            &processes[i].pid, 
            &processes[i].arrival_time, 
            &processes[i].burst_time);
        if(result != 3){
            printf("Error reading process data for process %d.\n", i + 1);
            fclose(file);
            return 1;
        }
        if(processes[i].pid <= 0){
            printf("Invalid PID for process %d. Must be greater than 0.\n", i + 1);
            fclose(file);
            return 1;
        }
        if(processes[i].arrival_time < 0){
            printf("Invalid Arrival Time for process %d. Must be non-negative.\n", i + 1);
            fclose(file);
            return 1;
        }
        if(processes[i].burst_time <= 0){
            printf("Invalid Burst Time for process %d. Must be greater than 0.\n", i + 1);
            fclose(file);
            return 1;
        }
        /* PIDs must be unique so the Gantt chart and tie-breaks stay unambiguous. */
        for(int j = 0; j < i; j++){
            if(processes[i].pid == processes[j].pid){
                printf("Duplicate PID found for process %d. PID must be unique.\n", i + 1);
                fclose(file);
                return 1;
            }
        }
        // Start each process with its full burst still left to run.
        processes[i].remaining_time = processes[i].burst_time;
    }
    /* Anything left in the file that is not whitespace is a format error. */
    int ch;
    while ((ch = fgetc(file)) != EOF) {
        if (!isspace(ch)) {
            printf("Error: Unexpected extra data in input file.\n");
            fclose(file);
            return 1;
        }
    }

    // Show the process list we loaded before running the schedulers.
    printf("\n");
    printf("Number of Processes: %d\n", count);
    printf("Process Data:\n");
    for(int i = 0; i < count; i++){
        printf("Process PID=%d, Arrival Time=%d, Burst Time=%d\n",
            processes[i].pid,
            processes[i].arrival_time,
            processes[i].burst_time);
    }
    
    fclose(file);
    printf("File Closed Successfully.\n");

    printf("\n");
    printf("============================================\n");
    printf("          SCHEDULING ALGORITHM MENU\n");
    printf("============================================\n\n");
    printf("  1. SPN (Shortest Process Next)\n");
    printf("  2. SRT (Shortest Remaining Time)\n");
    printf("  3. Round Robin\n");
    printf("  4. MLFQ (Multi-Level Feedback Queue)\n");
    printf("  5. Run all algorithms\n");
    printf("  6. Exit\n\n");
    printf("--------------------------------------------\n");
    while(1){
        int choice = read_number("  Enter your choice (1-6): ", 6);
        if(choice == -1){
            break;
        }
        if(choice == 0){
            printf("Invalid choice. Please enter a number between 1 and 6.\n");
            continue;
        }
        else if(choice == 1){
            printf("\n\n===== SPN =====\n");
            spn(processes, count);
        }
        else if(choice == 2){
            printf("\n\n===== SRT =====\n");
            srt(processes, count);
        }
        else if(choice == 3){
            int quantum = prompt_quantum();
            if(quantum == -1){
                break;
            }
            printf("\n\n===== Round Robin =====\n");
            round_robin(processes, count, quantum);
        }
        else if(choice == 4){
            printf("\n\n===== MLFQ =====\n");
            mlfq(processes, count);
        }
        else if(choice == 5){
            int quantum = prompt_quantum();
            if(quantum == -1){
                break;
            }
            printf("\n\n===== Running All Algorithms =====\n");
            spn(processes, count);
            srt(processes, count);
            round_robin(processes, count, quantum);
            mlfq(processes, count);
        }
        else if(choice == 6){
            printf("\n\n===== Exiting =====\n");
            break;
        }
    }
    return 0;
}
