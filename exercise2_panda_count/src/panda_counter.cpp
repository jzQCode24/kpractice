#include "panda_counter.h"

#include <algorithm>
#include <cstring>
#include <numeric>
#include <thread>
#include <vector>

namespace panda_count {
namespace {

const char kPattern[] = "Panda";
const std::size_t kPatternSize = 5;

std::uint64_t total_start_positions(std::uint64_t file_size) {
    if (file_size < kPatternSize) {
        return 0;
    }
    return file_size - static_cast<std::uint64_t>(kPatternSize) + 1;
}

std::uint64_t count_panda_range(const char* data,
                                std::uint64_t start_pos,
                                std::uint64_t end_pos) {
    std::uint64_t count = 0;
    const char* current = data + start_pos;
    const char* range_end = data + end_pos;

    while (current < range_end) {
        const std::size_t bytes_left =
            static_cast<std::size_t>(range_end - current);
        const void* found = std::memchr(current, 'P', bytes_left);
        if (found == 0) {
            break;
        }

        const char* candidate = static_cast<const char*>(found);
        if (candidate[1] == 'a' &&
            candidate[2] == 'n' &&
            candidate[3] == 'd' &&
            candidate[4] == 'a') {
            ++count;
        }

        current = candidate + 1;
    }

    return count;
}

}  // namespace

const char* pattern_text() {
    return kPattern;
}

std::size_t pattern_size() {
    return kPatternSize;
}

std::uint64_t count_panda_single_thread(const char* data, std::uint64_t file_size) {
    return count_panda_range(data, 0, total_start_positions(file_size));
}

ScanSummary scan_panda_single_thread(const char* data,
                                     std::uint64_t file_size,
                                     std::size_t max_offsets) {
    ScanSummary summary;
    summary.count = 0;
    summary.first_offsets.reserve(max_offsets);

    const std::uint64_t positions = total_start_positions(file_size);
    const char* current = data;
    const char* range_end = data + positions;

    while (current < range_end) {
        const std::size_t bytes_left =
            static_cast<std::size_t>(range_end - current);
        const void* found = std::memchr(current, 'P', bytes_left);
        if (found == 0) {
            break;
        }

        const char* candidate = static_cast<const char*>(found);
        if (candidate[1] == 'a' &&
            candidate[2] == 'n' &&
            candidate[3] == 'd' &&
            candidate[4] == 'a') {
            ++summary.count;
            if (summary.first_offsets.size() < max_offsets) {
                summary.first_offsets.push_back(
                    static_cast<std::uint64_t>(candidate - data));
            }
        }

        current = candidate + 1;
    }

    return summary;
}

std::uint64_t count_panda_multi_thread(const char* data,
                                       std::uint64_t file_size,
                                       unsigned int thread_count) {
    if (thread_count == 0) {
        return 0;
    }

    const std::uint64_t positions = total_start_positions(file_size);
    if (positions == 0) {
        return 0;
    }

    const unsigned int actual_threads = static_cast<unsigned int>(
        std::min<std::uint64_t>(positions, static_cast<std::uint64_t>(thread_count)));
    std::vector<std::uint64_t> partial_counts(actual_threads, 0);
    std::vector<std::thread> workers;
    workers.reserve(actual_threads);

    const std::uint64_t base_block = positions / actual_threads;
    const std::uint64_t remainder = positions % actual_threads;
    std::uint64_t next_begin = 0;

    for (unsigned int i = 0; i < actual_threads; ++i) {
        const std::uint64_t block_size =
            base_block + (i < remainder ? 1 : 0);
        const std::uint64_t begin = next_begin;
        const std::uint64_t end = begin + block_size;
        next_begin = end;

        workers.push_back(std::thread([data, begin, end, &partial_counts, i]() {
            partial_counts[i] = count_panda_range(data, begin, end);
        }));
    }

    for (std::size_t i = 0; i < workers.size(); ++i) {
        workers[i].join();
    }

    return std::accumulate(partial_counts.begin(), partial_counts.end(),
                           static_cast<std::uint64_t>(0));
}

}  // namespace panda_count
