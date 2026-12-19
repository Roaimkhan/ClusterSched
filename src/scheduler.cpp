#include "scheduler.hpp"

namespace clustersched {

bool schedule_job(const Job& job, std::vector<Node>& nodes) {
    for (auto& node : nodes) {
        int used_cpu = 0;
        int used_mem = 0;
        // Recompute free resources (mock: tracks job ids only, so we assume
        // each running job consumes its declared amount would need a job map;
        // here we do a simple capacity check placeholder).
        (void)used_cpu;
        (void)used_mem;

        if (node.cpu_cores >= job.cpu_cores && node.memory_mb >= job.memory_mb) {
            node.cpu_cores -= job.cpu_cores;
            node.memory_mb -= job.memory_mb;
            node.running_jobs.push_back(job.id);
            return true;
        }
    }
    return false;
}

}  // namespace clustersched
