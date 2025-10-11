#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <vector>
#include <queue>
#include <algorithm>
#include <climits>
using namespace std;

// CPU Scheduling Simulator
// Supports: FCFS, SJF (non-preemptive), Priority (non-preemptive),
// and Round Robin (preemptive) algorithms.

// Process structure
struct Proc {
    int pid, arrival, burst, priority;   // Basic process attributes
    int remaining, start_time = -1, finish_time = -1; // Runtime fields
    int wait = 0, tat = 0;               // Wait time & Turnaround time
};

// Event structure for Gantt chart
// Stores which process ran and during what time interval
struct Event { int pid; int t0, t1; };

// Function: read_processes()
// Reads processes from an input file and returns a sorted vector.
// Expected format per line: PID Arrival Burst Priority
// Lines starting with '#' are ignored as comments.

static vector<Proc> read_processes(const string& path) {
    ifstream in(path);
    if (!in) { cerr << "Error: cannot open " << path << "\n"; exit(1); }

    vector<Proc> ps;
    string line;

    while (getline(in, line)) {
        if (line.size()==0 || line[0]=='#') continue;   // skip comments or blanks
        istringstream ss(line);
        Proc p{};
        if (!(ss >> p.pid >> p.arrival >> p.burst >> p.priority)) continue;
        p.remaining = p.burst;
        ps.push_back(p);
    }

    if (ps.empty()) { cerr << "No processes parsed.\n"; exit(1); }

    // Sort by arrival time (and PID to break ties)
    sort(ps.begin(), ps.end(), [](auto& a, auto& b){
        if (a.arrival != b.arrival) return a.arrival < b.arrival;
        return a.pid < b.pid;
    });
    return ps;
}

// Function: print_results()
// Prints the Gantt chart, per-process metrics, averages,
// and CPU utilization.

static void print_results(const vector<Proc>& procs, const vector<Event>& timeline) {
    // Print textual Gantt chart
    cout << "\nGantt chart:\n";
    for (const auto& e : timeline) {
        if (e.pid == -1) cout << "| IDLE "; // CPU idle
        else cout << "| P" << e.pid << " ";
    }
    cout << "|\n";

    // Time scale
    cout << 0;
    for (const auto& e : timeline) cout << setw(6) << e.t1;
    cout << "\n\n";

    // Table header
    cout << left << setw(6) << "PID"
         << setw(10) << "Arrive"
         << setw(8)  << "Burst"
         << setw(9)  << "Finish"
         << setw(7)  << "Wait"
         << setw(7)  << "TAT" << "\n";

    double sumW=0, sumT=0;
    int last_finish = 0;

    // Per-process statistics
    for (auto& p : procs) {
        cout << left << setw(6) << p.pid
             << setw(10) << p.arrival
             << setw(8)  << p.burst
             << setw(9)  << p.finish_time
             << setw(7)  << p.wait
             << setw(7)  << p.tat << "\n";
        sumW += p.wait; sumT += p.tat;
        last_finish = max(last_finish, p.finish_time);
    }

    // Averages
    cout << fixed << setprecision(2);
    cout << "\nAverage WT: " << (sumW/procs.size())
         << "    Average TAT: " << (sumT/procs.size()) << "\n";

    // CPU Utilization (busy time / total time)
    int busy = 0;
    for (auto& e : timeline)
        if (e.pid != -1) busy += (e.t1 - e.t0);

    double util = last_finish ? (100.0 * busy / last_finish) : 0.0;
    cout << "CPU Utilization: " << util << "%\n";
}

// Function: finalize_metrics()
// Computes WT (Wait Time) and TAT (Turnaround Time) for all procs.

static void finalize_metrics(vector<Proc>& procs) {
    for (auto& p : procs) {
        p.tat = p.finish_time - p.arrival;
        p.wait = p.tat - p.burst;
    }
}

// FCFS: First-Come, First-Served Scheduling
// Non-preemptive, executes processes in order of arrival.

static vector<Event> run_fcfs(vector<Proc> procs) {
    vector<Event> ev;
    int t = 0;

    for (auto& p : procs) {
        if (t < p.arrival) {                // CPU idle until next arrival
            ev.push_back({-1, t, p.arrival});
            t = p.arrival;
        }
        p.start_time = t;
        t += p.burst;
        p.finish_time = t;
        ev.push_back({p.pid, p.start_time, p.finish_time});
    }

    finalize_metrics(procs);
    print_results(procs, ev);
    return ev;
}

// SJF (Shortest Job First) - Non-preemptive
// Chooses the ready process with the shortest burst time.

static vector<Event> run_sjf_nonpreemptive(vector<Proc> procs) {
    vector<Event> ev;
    int t = 0, n = (int)procs.size(), done = 0;
    vector<bool> vis(n,false);

    // Lambda to check if any process is ready
    auto ready_has = [&]() {
        for (int i=0;i<n;i++) if(!vis[i] && procs[i].arrival<=t) return true;
        return false;
    };

    // Lambda to pick process with shortest burst among ready ones
    auto pick = [&]() {
        int idx=-1;
        for (int i=0;i<n;i++) if(!vis[i] && procs[i].arrival<=t) {
            if (idx==-1 || procs[i].burst < procs[idx].burst ||
               (procs[i].burst == procs[idx].burst && procs[i].arrival < procs[idx].arrival))
                idx=i;
        }
        return idx;
    };

    // Main scheduling loop
    while (done<n) {
        if (!ready_has()) {
            // Jump to next process arrival if CPU idle
            int next_t = INT_MAX;
            for (auto& p:procs) if (p.finish_time==-1) next_t=min(next_t, p.arrival);
            ev.push_back({-1, t, next_t});
            t = next_t;
        } else {
            int i = pick();
            procs[i].start_time = t;
            t += procs[i].burst;
            procs[i].finish_time = t;
            vis[i]=true; done++;
            ev.push_back({procs[i].pid, procs[i].start_time, procs[i].finish_time});
        }
    }

    finalize_metrics(procs);
    print_results(procs, ev);
    return ev;
}

// Priority Scheduling - Non-preemptive
// Picks the ready process with the highest priority (lowest value)
static vector<Event> run_priority_nonpreemptive(vector<Proc> procs) {
    vector<Event> ev;
    int t = 0, n = (int)procs.size(), done = 0;
    vector<bool> vis(n,false);

    auto ready_has = [&]() {
        for (int i=0;i<n;i++) if(!vis[i] && procs[i].arrival<=t) return true;
        return false;
    };

    auto pick = [&]() {
        int idx=-1;
        for (int i=0;i<n;i++) if(!vis[i] && procs[i].arrival<=t) {
            if (idx==-1 || procs[i].priority < procs[idx].priority ||
               (procs[i].priority == procs[idx].priority && procs[i].arrival < procs[idx].arrival))
                idx=i;
        }
        return idx;
    };

    while (done<n) {
        if (!ready_has()) {
            // CPU idle until next arrival
            int next_t = INT_MAX;
            for (auto& p:procs) if (p.finish_time==-1) next_t=min(next_t, p.arrival);
            ev.push_back({-1, t, next_t});
            t = next_t;
        } else {
            int i = pick();
            procs[i].start_time = t;
            t += procs[i].burst;
            procs[i].finish_time = t;
            vis[i]=true; done++;
            ev.push_back({procs[i].pid, procs[i].start_time, procs[i].finish_time});
        }
    }

    finalize_metrics(procs);
    print_results(procs, ev);
    return ev;
}

// Round Robin Scheduling
// Preemptive scheduling with a fixed time quantum q.
static vector<Event> run_rr(vector<Proc> procs, int q) {
    vector<Event> ev;
    int t = 0;
    queue<int> rq;                     // Ready queue (stores process indices)
    int n = (int)procs.size(), finished = 0;

    // Initialize with earliest arrival
    int earliest = procs.front().arrival;
    if (t < earliest) {
        ev.push_back({-1, t, earliest});
        t = earliest;
    }
    for (int i=0;i<n;i++) if (procs[i].arrival<=t) rq.push(i);

    // Main loop
    while (finished < n) {
        if (rq.empty()) {
            // No process ready → skip to next arrival
            int next_t = INT_MAX;
            for (int i=0;i<n;i++) if (procs[i].remaining>0) next_t = min(next_t, procs[i].arrival);
            if (t < next_t) { ev.push_back({-1, t, next_t}); t = next_t; }
            for (int i=0;i<n;i++) if (procs[i].arrival<=t && procs[i].remaining>0) rq.push(i);
            continue;
        }

        int i = rq.front(); rq.pop();
        if (procs[i].start_time==-1) procs[i].start_time = t; // first time executed

        int run = min(q, procs[i].remaining);
        int t0 = t;
        t += run;
        procs[i].remaining -= run;

        // Add newly arrived processes to queue
        for (int j=0;j<n;j++)
            if (procs[j].remaining>0 && procs[j].arrival > t0 && procs[j].arrival <= t)
                rq.push(j);

        // If process finished, record finish time; else requeue
        if (procs[i].remaining==0) {
            procs[i].finish_time = t;
            finished++;
        } else rq.push(i);

        ev.push_back({procs[i].pid, t0, t});
    }

    finalize_metrics(procs);
    print_results(procs, ev);
    return ev;
}

// main()
// Handles CLI arguments and dispatches to the chosen algorithm.
// Usage:
//   ./scheduler -f processes.txt -a fcfs
//   ./scheduler -f processes.txt -a sjf
//   ./scheduler -f processes.txt -a priority
//   ./scheduler -f processes.txt -a rr -q 2
int main(int argc, char** argv) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string file;
    string algo;
    int quantum = 2;

    // Parse CLI arguments
    for (int i=1;i<argc;i++) {
        string a = argv[i];
        if (a=="-f" && i+1<argc) file = argv[++i];
        else if (a=="-a" && i+1<argc) algo = argv[++i];
        else if ((a=="-q" || a=="--quantum") && i+1<argc) quantum = stoi(argv[++i]);
        else if (a=="-h" || a=="--help") {
            cerr << "Usage: " << argv[0] << " -f processes.txt -a {fcfs|sjf|rr|priority} [-q N]\n";
            return 0;
        }
    }

    if (file.empty() || algo.empty()) {
        cerr << "Error: missing -f or -a. Try -h.\n";
        return 1;
    }

    // Load process list
    auto ps = read_processes(file);

    // Dispatch based on chosen algorithm
    if (algo=="fcfs") run_fcfs(ps);
    else if (algo=="sjf") run_sjf_nonpreemptive(ps);
    else if (algo=="priority") run_priority_nonpreemptive(ps);
    else if (algo=="rr") run_rr(ps, quantum);
    else {
        cerr << "Unknown algorithm.\n";
        return 1;
    }

    return 0;
}
