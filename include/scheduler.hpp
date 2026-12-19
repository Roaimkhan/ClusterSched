#pragma once

#include <string>
#include <vector>

namespace clustersched {

struct Job {
    int id;
    std::string name;
    int cpu_cores;
    int memory_mb;
};

struct Node {
    int id;
    std::string hostname;
    int cpu_cores;
    int memory_mb;
    std::vector<int> running_jobs;
};

// Simple greedy scheduler: assigns a job to the first node with enough free
// resources. Returns true if the job was scheduled, false if no node fits.
bool schedule_job(const Job& job, std::vector<Node>& nodes);

}  // namespace clustersched
