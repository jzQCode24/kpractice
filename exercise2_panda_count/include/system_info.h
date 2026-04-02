#pragma once

namespace panda_count {

struct CpuInfo {
    unsigned int physical_cores;
    unsigned int logical_threads;
};

CpuInfo detect_cpu_info();

}  // namespace panda_count
