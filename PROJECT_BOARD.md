# CPU Scheduling Simulator Project Board

Work on one task and one phase at a time. Run the phase test before moving on. If it fails, stay in that phase and rerun the test after the fix. **Next** marks the only phase ready to start.

Before marking a coding phase **Done**, compare the diff with the latest repository changes and surrounding code. Match the existing structure, naming, comments, syntax, and formatting. Keep style edits within the changed code, then rerun the phase test after any adjustments.

| Phase | Work | Status | Test before moving on |
| --- | --- | --- | --- |
| 1.1 Standalone Round Robin input | Reproduce the failure, read menu choices and quantum input by line, and enforce the 1–5 limit. | Done | Round Robin ran with `1`, `2`, and `5`. Invalid choices and quanta could be retried. End of input exited cleanly. |
| 1.2 Run All quantum input | Reuse the Round Robin prompt before running any schedulers. Remove the zero default. | Done | Run All worked as the first choice and after an individual run. Each invocation requested its own quantum. Invalid quanta could be retried. |
| 2.1 Throughput | Calculate and print throughput for SPN, SRT, and MLFQ using completed processes divided by elapsed simulation time. | Done | All four reported `0.1765` for the idle workload (3 processes over 17 units) and `0.1538` for the assignment sample (4 over 26). |
| 2.2 Throughput | Return the five summary metrics from each scheduler for the menu. | Done | All five returned values matched each scheduler's printed output on the idle workload and assignment sample. |
| 3.1 Compare All Algorithms | Run all four schedulers on separate copies of the selected workload using the shared quantum prompt. | **Next** | Select Compare All as the first action and enter `3`. Confirm all four finish and return to the menu. Repeating Compare All gives identical results. |
| 3.2 Compare All Algorithms | Print one row per scheduler with average waiting, turnaround, and response times, CPU utilization, and throughput. | Queued | The table has four rows and five metrics per row. Compare each row with its individual run on the assignment sample using the same quantum. |
| 4.1 Test case menu | Make the existing file loader accept a selected filename while keeping its validation. | Queued | Load the default file and a saved case. A missing or malformed file produces a clear error. |
| 4.2 Test case menu | List the saved workloads and let users switch cases within the menu. | Queued | Select individual and Compare All runs on different workloads. Confirm each uses the chosen file. |
| 5.1 Final verification | Check the assignment test scenarios and sample output. | Queued | Cover the one-process case, ties, idle gaps, preemption, MLFQ demotion, invalid input, quantum `1`, and quantum `5` on a workload whose bursts are all below `5`. |
| 5.2 Final verification | Rehearse the demo on a Linux or WSL build. | Queued | Run `Preemption → Idle Periods → Preemption` in one session and confirm both Preemption results match. Check the SRT and MLFQ per-process output and include the official sample among the submitted test files. |

**Required output to coordinate:** Assign an owner for printing per-process completion, turnaround, waiting, and response times in SRT and MLFQ before final verification.

**Done:** Four demo workloads are saved in `test_cases/`. The existing menu can run SPN, SRT, and MLFQ individually.
