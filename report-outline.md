
# CPU Scheduling Project – Report (Outline)

## 1. Introduction
- Problem statement and goals
- Algorithms implemented: FCFS, non-preemptive SJF, Round-Robin (q=2), non-preemptive Priority

## 2. Design & Implementation
- Data model: `Proc{pid, arrival, burst, priority}`; event timeline for Gantt
- Ready-queue policy per algorithm; tie-breaking rules
- Handling idle time gaps when no process is ready

## 3. Experiments
- Input set A (`processes.txt`)
- Runs & outputs:
  - FCFS
  - SJF (non-preemptive)
  - Priority (non-preemptive)
  - RR (q=2 and q=4) – compare

## 4. Results & Analysis
- Table of average WT/TAT and CPU utilization for each algorithm
- Discussion: fairness vs. response time; effects of quantum; SJF optimality caveat

## 5. Challenges & Future Work
- Parsing & robustness; tie-breakers; RR enqueue policy
- Possible extensions: preemptive SJF (SRTF), preemptive Priority, I/O bursts

## 6. Conclusion
- Which algorithm performed best on your workloads and why
