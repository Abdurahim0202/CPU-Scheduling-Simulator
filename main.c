#include <stdio.h>
#include <ctype.h>
#include "scheduler.h"

/*
 * Reads processes.txt, checks the data, then runs one scheduler.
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
    FILE *file = fopen("processes.txt", "r");

    if(file == NULL){
        printf("Error opening file.\n");
        return 1;
    }
    printf("File Opened Successfully.\n");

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

    /* Uncomment the scheduler you want to run. Only one should be active. */
    //spn(processes, count);
    //srt(processes, count); 
    round_robin(processes, count, 2);

    return 0;
}
