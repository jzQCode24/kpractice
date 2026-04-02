#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace panda_count {

struct ScanSummary {
    std::uint64_t count;
    std::vector<std::uint64_t> first_offsets;
};

const char* pattern_text();
std::size_t pattern_size();

std::uint64_t count_panda_single_thread(const char* data, std::uint64_t file_size);

ScanSummary scan_panda_single_thread(const char* data,
                                     std::uint64_t file_size,
                                     std::size_t max_offsets);

std::uint64_t count_panda_multi_thread(const char* data,
                                       std::uint64_t file_size,
                                       unsigned int thread_count);

}  // namespace panda_count
