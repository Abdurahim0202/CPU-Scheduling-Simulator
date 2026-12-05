#include <stdio.h>
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "scheduler.h"

#define MAX_QUANTUM 5
#define MAX_PROCESSES 100

/* Workloads available from the test case menu. */
typedef struct {
    const char *name;
    const char *filename;
} TestCase;

static const TestCase test_cases[] = {
    {"Default workload", "processes.txt"},
    {"Idle Periods", "test_cases/01_idle_periods.txt"},
    {"Preemption", "test_cases/02_preemption.txt"},
    {"Mixed Bursts", "test_cases/03_mixed_bursts.txt"},
    {"Tie Breaking", "test_cases/04_tie_breaking.txt"}
};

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

// Print one scheduler's overall results in the comparison table.
static void print_comparison_row(const char *name, SchedulerStats stats){
    printf("%-16s %12.2f %15.2f %13.2f %12.2f%% %22.4f\n",
           name, stats.average_waiting_time, stats.average_turnaround_time,
           stats.average_response_time, stats.cpu_utilization, stats.throughput);
}

/*
 * Load a process file and return the number of processes, or 0 on error.
 * Keep the current process list until the entire file has been validated.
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
static int load_processes(const char *filename, Process processes[]){
    // Open the input file so we can read the process list.
    FILE *file = fopen(filename, "r");

    if(file == NULL){
        printf("Error opening file: %s\n", filename);
        return 0;
    }
    printf("File Opened Successfully.\n");

    // Read the first line to see how many processes to expect.
    int count = 0;
    int result; 
    result = fscanf(file, "%d", &count);

    if(result != 1){
        printf("Error reading process count from file.\n");
        fclose(file);
        return 0;
    }

    if(count <= 0 || count > MAX_PROCESSES){
        printf("Invalid process count: %d. Must be between 1 and %d.\n", count, MAX_PROCESSES);
        fclose(file);
        return 0;
    }
    
    /* Zero-fill so metric fields start at 0 before a scheduler writes them. */
    Process loaded_processes[MAX_PROCESSES] = {0};
    // Read each process's ID, arrival time, and burst time, then check the values.
    for (int i = 0; i < count; i++){
        result = fscanf(file, "%d %d %d", 
            &loaded_processes[i].pid,
            &loaded_processes[i].arrival_time,
            &loaded_processes[i].burst_time);
        if(result != 3){
            printf("Error reading process data for process %d.\n", i + 1);
            fclose(file);
            return 0;
        }
        if(loaded_processes[i].pid <= 0){
            printf("Invalid PID for process %d. Must be greater than 0.\n", i + 1);
            fclose(file);
            return 0;
        }
        if(loaded_processes[i].arrival_time < 0){
            printf("Invalid Arrival Time for process %d. Must be non-negative.\n", i + 1);
            fclose(file);
            return 0;
        }
        if(loaded_processes[i].burst_time <= 0){
            printf("Invalid Burst Time for process %d. Must be greater than 0.\n", i + 1);
            fclose(file);
            return 0;
        }
        /* PIDs must be unique so the Gantt chart and tie-breaks stay unambiguous. */
        for(int j = 0; j < i; j++){
            if(loaded_processes[i].pid == loaded_processes[j].pid){
                printf("Duplicate PID found for process %d. PID must be unique.\n", i + 1);
                fclose(file);
                return 0;
            }
        }
        // Start each process with its full burst still left to run.
        loaded_processes[i].remaining_time = loaded_processes[i].burst_time;
    }
    /* Anything left in the file that is not whitespace is a format error. */
    int ch;
    while ((ch = fgetc(file)) != EOF) {
        if (!isspace(ch)) {
            printf("Error: Unexpected extra data in input file.\n");
            fclose(file);
            return 0;
        }
    }
    if(ferror(file)){
        printf("Error reading file: %s\n", filename);
        fclose(file);
        return 0;
    }

    memcpy(processes, loaded_processes, count * sizeof processes[0]);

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
    return count;
}

int main(){
    Process processes[MAX_PROCESSES];
    int count = load_processes(test_cases[0].filename, processes);
    if(count > 0){
        printf("Current test case: %s\n", test_cases[0].name);
    }

    // Schedulers update the working copy, leaving the input ready for another run.
    Process run_processes[MAX_PROCESSES];

    while(1){
        printf("\n");
        printf("============================================\n");
        printf("          SCHEDULING ALGORITHM MENU\n");
        printf("============================================\n\n");
        printf("  1. SPN (Shortest Process Next)\n");
        printf("  2. SRT (Shortest Remaining Time)\n");
        printf("  3. Round Robin\n");
        printf("  4. MLFQ (Multi-Level Feedback Queue)\n");
        printf("  5. Compare All Algorithms\n");
        printf("  6. Exit\n");
        printf("  7. Select Test Case\n\n");
        printf("--------------------------------------------\n");
        int choice = read_number("  Enter your choice (1-7): ", 7);
        if(choice == -1){
            break;
        }
        if(choice == 0){
            printf("Invalid choice. Please enter a number between 1 and 7.\n");
            continue;
        }
        if(choice == 6){
            printf("\n\n===== Exiting =====\n");
            break;
        }
        if(choice == 7){
            int case_count = sizeof test_cases / sizeof test_cases[0];
            int back_choice = case_count + 1;
            printf("\n===== Select Test Case =====\n");
            for(int i = 0; i < case_count; i++){
                printf("  %d. %s\n", i + 1, test_cases[i].name);
            }
            printf("  %d. Back\n", back_choice);
            int selection = read_number("  Enter your test case choice: ", back_choice);
            if(selection == -1){
                break;
            }
            if(selection == 0){
                printf("Invalid test case choice. Please enter a number between 1 and %d.\n", back_choice);
            }
            else if(selection != back_choice){
                const TestCase *selected_case = &test_cases[selection - 1];
                int loaded_count = load_processes(selected_case->filename, processes);
                if(loaded_count > 0){
                    count = loaded_count;
                    printf("Current test case: %s\n", selected_case->name);
                }
            }
            continue;
        }
        if(count == 0){
            printf("No workload loaded. Use option 7 to select a test case.\n");
            continue;
        }

        // The number of processes can change when a different test case is loaded.
        size_t process_bytes = count * sizeof processes[0];
        if(choice == 1){
            printf("\n\n===== SPN =====\n");
            memcpy(run_processes, processes, process_bytes);
            spn(run_processes, count);
        }
        else if(choice == 2){
            printf("\n\n===== SRT =====\n");
            memcpy(run_processes, processes, process_bytes);
            srt(run_processes, count);
        }
        else if(choice == 3){
            int quantum = prompt_quantum();
            if(quantum == -1){
                break;
            }
            printf("\n\n===== Round Robin =====\n");
            memcpy(run_processes, processes, process_bytes);
            round_robin(run_processes, count, quantum);
        }
        else if(choice == 4){
            printf("\n\n===== MLFQ =====\n");
            memcpy(run_processes, processes, process_bytes);
            mlfq(run_processes, count);
        }
        else if(choice == 5){
            int quantum = prompt_quantum();
            if(quantum == -1){
                break;
            }
            // Restore the same starting process data before each scheduler runs.
            printf("\n\n===== SPN =====\n");
            memcpy(run_processes, processes, process_bytes);
            SchedulerStats spn_stats = spn(run_processes, count);

            printf("\n\n===== SRT =====\n");
            memcpy(run_processes, processes, process_bytes);
            SchedulerStats srt_stats = srt(run_processes, count);

            printf("\n\n===== Round Robin =====\n");
            memcpy(run_processes, processes, process_bytes);
            SchedulerStats rr_stats = round_robin(run_processes, count, quantum);

            printf("\n\n===== MLFQ =====\n");
            memcpy(run_processes, processes, process_bytes);
            SchedulerStats mlfq_stats = mlfq(run_processes, count);

            char rr_name[32];
            snprintf(rr_name, sizeof rr_name, "RR (q=%d)", quantum);
            printf("\n===== Compare All Algorithms =====\n");
            printf("%-16s %12s %15s %13s %13s %22s\n", "Algorithm",
                   "Avg Waiting", "Avg Turnaround", "Avg Response",
                   "CPU Util.", "Throughput (proc/unit)");
            print_comparison_row("SPN", spn_stats);
            print_comparison_row("SRT", srt_stats);
            print_comparison_row(rr_name, rr_stats);
            print_comparison_row("MLFQ", mlfq_stats);
        }
    }
    return 0;
}
