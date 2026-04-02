#include "system_info.h"

#include <cstddef>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace panda_count {
namespace {

unsigned int fallback_logical_threads() {
    const DWORD count = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    return count == 0 ? 1u : static_cast<unsigned int>(count);
}

#ifdef _WIN32
unsigned int detect_physical_core_count_windows() {
    DWORD length = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, 0, &length);
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || length == 0) {
        return fallback_logical_threads();
    }

    std::vector<unsigned char> buffer(length);
    PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX info =
        reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(&buffer[0]);

    if (!GetLogicalProcessorInformationEx(RelationProcessorCore, info, &length)) {
        return fallback_logical_threads();
    }

    unsigned int cores = 0;
    unsigned char* current = &buffer[0];
    unsigned char* end = current + length;
    while (current < end) {
        PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX entry =
            reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(current);
        ++cores;
        current += entry->Size;
    }

    return cores == 0 ? fallback_logical_threads() : cores;
}
#endif

}  // namespace

CpuInfo detect_cpu_info() {
    CpuInfo info;
    info.logical_threads = fallback_logical_threads();

#ifdef _WIN32
    info.physical_cores = detect_physical_core_count_windows();
#else
    info.physical_cores = info.logical_threads;
#endif

    if (info.physical_cores == 0) {
        info.physical_cores = info.logical_threads == 0 ? 1u : info.logical_threads;
    }
    if (info.logical_threads == 0) {
        info.logical_threads = info.physical_cores;
    }

    return info;
}

}  // namespace panda_count
