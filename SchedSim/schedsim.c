#include <stdlib.h>
#include <limits.h>

void findWaitingTimeFCFS(ProcessType plist[], int n) {
    int completed = 0;
    int t = 0;
    int is_completed[n];
    
    for (int i = 0; i < n; i++) {
        is_completed[i] = 0;
    }

    // Process jobs strictly by earliest arrival time
    while (completed < n) {
        int min_art = INT_MAX;
        int idx = -1;

        // Find the uncompleted process that arrived first
        for (int i = 0; i < n; i++) {
            if (!is_completed[i] && plist[i].art < min_art) {
                min_art = plist[i].art;
                idx = i;
            }
        }

        if (idx != -1) {
            // If the CPU is idle, fast-forward time to the arrival time
            if (t < plist[idx].art) {
                t = plist[idx].art; 
            }
            // Waiting time = time execution starts - arrival time
            plist[idx].wt = t - plist[idx].art;
            // Advance time by burst time
            t += plist[idx].bt;
            is_completed[idx] = 1;
            completed++;
        }
    }
}
// Helper comparator to sort array of pointers by Priority (Descending)
// Tie-breaker: Arrival time (Ascending)
int comparePriorityArrival(const void *a, const void *b) {
    ProcessType *p1 = *(ProcessType **)a;
    ProcessType *p2 = *(ProcessType **)b;
    
    if (p1->pri != p2->pri) {
        return p2->pri - p1->pri; // Higher number = Higher priority
    }
    return p1->art - p2->art;     // First come, first served for ties
}

void findWaitingTimePriority(ProcessType plist[], int n) {
    int completed = 0;
    int t = 0;
    int is_completed[n];
    ProcessType* arrived[n]; // Temporary array to hold arrived processes
    
    for (int i = 0; i < n; i++) {
        is_completed[i] = 0;
    }

    while (completed < n) {
        int count = 0;
        
        // 1. Gather all processes that have arrived and aren't finished
        for (int i = 0; i < n; i++) {
            if (plist[i].art <= t && !is_completed[i]) {
                arrived[count++] = &plist[i];
            }
        }

        if (count > 0) {
            // 2. Sort ONLY the arrived processes using qsort
            qsort(arrived, count, sizeof(ProcessType*), comparePriorityArrival);
            
            // 3. Apply FCFS logic to the highest priority process (index 0)
            ProcessType* top_process = arrived[0];
            
            top_process->wt = t - top_process->art;
            t += top_process->bt;
            
            // Mark it as completed in the main array
            for (int i = 0; i < n; i++) {
                if (&plist[i] == top_process) {
                    is_completed[i] = 1;
                    break;
                }
            }
            completed++;
        } else {
            // If no processes have arrived yet, advance time
            t++;
        }
    }
}
void findWaitingTimeSJF(ProcessType plist[], int n) {
    int rem_bt[n];
    for (int i = 0; i < n; i++) {
        rem_bt[i] = plist[i].bt;
    }

    int completed = 0, t = 0;
    
    while (completed < n) {
        int shortest = -1;
        int min_bt = INT_MAX;
        
        // Find process with minimum remaining time among arrived processes
        for (int j = 0; j < n; j++) {
            if (plist[j].art <= t && rem_bt[j] > 0 && rem_bt[j] < min_bt) {
                min_bt = rem_bt[j];
                shortest = j;
            }
        }

        if (shortest == -1) {
            t++; // CPU is idle
            continue;
        }

        // Execute for 1 time unit
        rem_bt[shortest]--;
        t++;

        // If a process finishes
        if (rem_bt[shortest] == 0) {
            completed++;
            // Calculate waiting time: Completion time - Arrival Time - Burst Time
            plist[shortest].wt = t - plist[shortest].art - plist[shortest].bt;
            
            if (plist[shortest].wt < 0) {
                plist[shortest].wt = 0;
            }
        }
    }
}
void findWaitingTimeRR(ProcessType plist[], int n, int quantum) {
    int rem_bt[n];
    int t = 0;
    int completed = 0;
    
    // Simple array-based queue simulation
    int queue[1000]; 
    int front = 0, rear = 0;
    int in_queue[n];
    
    for (int i = 0; i < n; i++) {
        rem_bt[i] = plist[i].bt;
        in_queue[i] = 0;
        plist[i].wt = 0;
    }

    // Find the absolute earliest arrival time to jumpstart 't'
    int min_arrival = INT_MAX;
    for(int i = 0; i < n; i++) {
        if(plist[i].art < min_arrival) min_arrival = plist[i].art;
    }
    t = min_arrival;

    // Enqueue processes that arrive at the starting time
    for(int i = 0; i < n; i++) {
        if(plist[i].art == t) {
            queue[rear++] = i;
            in_queue[i] = 1;
        }
    }

    while (completed < n) {
        // If queue is empty, advance time and look for new arrivals
        if (front == rear) {
            t++;
            for(int i = 0; i < n; i++) {
                if(plist[i].art == t && rem_bt[i] > 0 && !in_queue[i]) {
                    queue[rear++] = i;
                    in_queue[i] = 1;
                }
            }
            continue;
        }

        // Dequeue process
        int i = queue[front++];
        in_queue[i] = 0;

        int time_to_run = (rem_bt[i] > quantum) ? quantum : rem_bt[i];
        int old_t = t;
        
        t += time_to_run;
        rem_bt[i] -= time_to_run;

        // CRITICAL: Enqueue any NEW processes that arrived while process 'i' was running
        for (int curr_t = old_t + 1; curr_t <= t; curr_t++) {
            for (int j = 0; j < n; j++) {
                if (plist[j].art == curr_t && rem_bt[j] > 0 && !in_queue[j] && j != i) {
                    queue[rear++] = j;
                    in_queue[j] = 1;
                }
            }
        }

        // Re-enqueue the current process if it's not finished
        if (rem_bt[i] > 0) {
            queue[rear++] = i;
            in_queue[i] = 1;
        } else {
            completed++;
            // Calculate waiting time
            plist[i].wt = t - plist[i].art - plist[i].bt;
        }
    }
}
void findTurnAroundTime(ProcessType plist[], int n) {
    for (int i = 0; i < n; i++) {
        plist[i].tat = plist[i].wt + plist[i].bt;
    }
}