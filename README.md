# CPU Scheduling Simulator

**CMPS 311 — Operating Systems | Fall 2026 | Group Project II**

## Overview

This project is a CPU scheduling simulator written in **C** for **Linux or Windows Subsystem for Linux (WSL)**. It reads process information from a text file and demonstrates how four scheduling algorithms allocate CPU time:

- **Shortest Process Next (SPN)**
- **Shortest Remaining Time (SRT)**
- **Round Robin (RR)**
- **Multilevel Feedback Queue (MLFQ)**

The simulator prints scheduling timelines (Gantt charts) and performance measurements so the algorithms can be compared using the same workload.

## Project Files

| File | Purpose |
| --- | --- |
| `main.c` | Loads and validates process files, handles the test case and scheduler menus, and prints the comparison table. |
| `scheduler.h` | Defines the shared `Process` structure and scheduling function declarations. |
| `scheduler.c` | Implements SPN, SRT, and Round Robin, including their scheduling output. |
| `mlfq.c` | Implements MLFQ queues, process admission, execution, demotion, preemption, and timeline output. |
| `test_cases/` | Official sample input and five additional workloads. |

## Requirements

- Linux or WSL
- GCC with C11 support
- A terminal

No external scheduling libraries are required.

## Compile and Run

Open a terminal in the project directory and compile:

```bash
gcc -Wall -Wextra -std=c11 main.c scheduler.c mlfq.c -o scheduler
```

Run the simulator:

```bash
./scheduler
```

Choose **1–4** for an individual scheduler, **5** to compare all four, or **6** to exit. After choosing a scheduler, pick a test case. Round Robin and Compare All then ask for an integer quantum from **1 to 5**. MLFQ uses its own fixed queue quanta.

For example:

```text
Enter the Round Robin time quantum (1-5): 2
```

The test case menu offers **Required Sample** (`test_cases/00_required_sample.txt`) and five other workloads, including **Single Process** (`test_cases/05_single_process.txt`). Choose **Back** to return to the scheduler menu. The full scheduler menu appears again after each run. Run the program from the project directory so it can find the input files.

## Input Format

The default file and saved test cases use this format:

```text
4
1 0 12
2 2 7
3 4 3
4 5 1
```

The **first line** gives the number of processes. Each following line contains:

```text
PID Arrival_Time Burst_Time
```

The input rules are:

- Between **1 and 100** processes.
- Each PID must be a unique positive integer.
- Arrival times must be nonnegative integers.
- Burst times must be positive integers.
- Input processes do not need to be sorted by arrival time.
- Several processes may share the same arrival time.

The input reader reports errors for invalid counts, missing or malformed process records, invalid field values, duplicate PIDs, and unexpected extra data. Round Robin also checks that the entered quantum is a positive integer.

## Scheduling Algorithms

### Shortest Process Next (SPN)

SPN is **nonpreemptive**. Among the processes that have arrived, it selects the one with the shortest burst time and runs it until completion. Equal burst times are resolved by earlier arrival time, then smaller PID. If no process is ready, the CPU remains idle until the next arrival.

### Shortest Remaining Time (SRT)

SRT is **preemptive**. It selects the ready process with the shortest remaining CPU time, reconsidering its choice as execution progresses. When remaining times tie, the currently running process continues if it is among the tied candidates; otherwise, earlier arrival time and then smaller PID determine the order.

### Round Robin (RR)

Round Robin uses a **FIFO ready queue** and a user-supplied time quantum. A process executes until it finishes or its quantum expires. An unfinished process returns to the back of the ready queue. New arrivals enter the queue in arrival order, with smaller PIDs first for simultaneous arrivals.

### Multilevel Feedback Queue (MLFQ)

MLFQ uses three priority queues:

| Queue | Priority | Time quantum |
| --- | --- | ---: |
| Q0 | Highest | 2 |
| Q1 | Medium | 4 |
| Q2 | Lowest | 8 |

All new processes enter **Q0**. The scheduler always chooses from the highest-priority nonempty queue and applies Round Robin within each queue.

- If a process uses all of its Q0 quantum without finishing, it moves to **Q1**.
- If it uses all of its Q1 quantum without finishing, it moves to **Q2**.
- In Q2, an unfinished process returns to the back of Q2 after its quantum expires.
- When a new Q0 process arrives during lower-priority execution, the running process is interrupted, retains its unused quantum, and returns to the **front of its current queue**.

The MLFQ output identifies queue levels, prints queue movement messages, and combines adjacent execution intervals for the same process in the same queue.

## Output and Performance Measurements

The program produces text-based Gantt charts showing execution order and interval boundaries, including `IDLE` periods. The algorithms calculate process statistics using:

| Metric | Calculation |
| --- | --- |
| Completion time (CT) | Time the process finishes |
| Turnaround time (TAT) | CT − arrival time |
| Waiting time (WT) | TAT − burst time |
| Response time (RespT) | First CPU start time − arrival time |

All four algorithms display average waiting, turnaround, and response times, CPU utilization, and throughput. Compare All shows the five metrics together in one table.

For reference:

- **CPU utilization** = CPU busy time ÷ total simulation time × 100%
- **Throughput** = completed processes ÷ total simulation time

Total simulation time begins at time 0 and includes idle periods.

### Example MLFQ timeline

For the sample input above, the verified MLFQ execution intervals were:

```text
[0 - 2] P1 (Q0)
[2 - 4] P2 (Q0)
[4 - 6] P3 (Q0)
[6 - 7] P4 (Q0)
[7 - 11] P1 (Q1)
[11 - 15] P2 (Q1)
[15 - 16] P3 (Q1)
[16 - 22] P1 (Q2)
[22 - 23] P2 (Q2)
```

The improved version also prints queue movements, such as `Time 2: P1 moved from Q0 to Q1`.

## Testing

Development included manual testing of SPN, SRT, and MLFQ across multiple process configurations. Following integration with RR, all four algorithms were compiled and run together on an idle-period workload and a staggered-arrival workload.

Representative inputs used during development are below. For the official sample, choose **Required Sample** in the test case menu.

**Test A — Staggered arrivals and different burst times**

```text
4
1 0 12
2 2 7
3 4 3
4 5 1
```

Checks arrival handling, nonpreemptive and preemptive scheduling, RR rotation, MLFQ demotion, and Gantt output.

**Test B — Simultaneous arrivals**

```text
4
4 0 6
2 0 2
3 0 4
1 0 3
```

Checks sorting and tie-breaking when file order differs from PID order.

**Test C — Idle intervals**

```text
3
1 0 2
2 8 3
3 15 2
```

Checks gaps when no process is ready, including repeated idle periods.

**Test D — MLFQ higher-priority preemption**

```text
2
1 0 12
2 3 2
```

Checks that a Q1 process is interrupted by a new Q0 arrival and later resumes with its unused quantum.

**Test E — Long bursts and repeated Q2 execution**

```text
4
1 0 25
2 1 18
3 2 12
4 3 7
```

Checks repeated execution and completion after multiple quantum expirations.

The team also tested initial idle time and processes finishing exactly at MLFQ quantum boundaries. These are **manual test results**, not an automated regression suite. Additional verification is recommended for invalid inputs, RR quantum extremes, and repeated-run consistency.

## Current Scope and Remaining Improvements

All four schedulers print completion, turnaround, waiting, and response times for each process. SRT, Round Robin, and MLFQ show these values in a table with the process ID, arrival time, and burst time.

## AI Assistance

ChatGPT was used during development to explain scheduling concepts, review C code, troubleshoot MLFQ execution and preemption logic, develop test scenarios, interpret Gantt charts, assist with Git merge conflicts, and draft documentation. The team remained responsible for implementing, compiling, testing, and understanding the submitted program.
