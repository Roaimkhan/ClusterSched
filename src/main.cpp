#include <iostream>

#include "scheduler.hpp"

int main() {
    using namespace clustersched;

    std::vector<Node> nodes = {
        {0, "node-0", 16, 32768, {}},
        {1, "node-1", 8, 16384, {}},
    };

    std::vector<Job> jobs = {
        {101, "train-resnet", 4, 8192},
        {102, "infer-batch", 2, 4096},
        {103, "big-job", 32, 65536},  // won't fit anywhere
    };

    for (const auto& job : jobs) {
        if (schedule_job(job, nodes)) {
            std::cout << "scheduled job " << job.id << " (" << job.name << ")\n";
        } else {
            std::cout << "rejected job " << job.id << " (" << job.name << ")\n";
        }
    }

    for (const auto& node : nodes) {
        std::cout << node.hostname << ": " << node.cpu_cores << " cores free, "
                  << node.memory_mb << " MB free\n";
    }
    return 0;
}
