#include "file_view.h"
#include "panda_counter.h"
#include "system_info.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct BenchmarkResult {
    std::string name;
    unsigned int thread_count;
    std::uint64_t count;
    double elapsed_ms;
    double gib_per_sec;
};

bool file_exists(const std::string& path) {
    std::ifstream input(path.c_str(), std::ios::binary);
    return input.good();
}

std::uint64_t get_file_size_bytes(const std::string& path) {
    std::ifstream input(path.c_str(), std::ios::binary);
    if (!input) {
        throw std::runtime_error("Failed to open input file for size query.");
    }

    input.seekg(0, std::ios::end);
    return static_cast<std::uint64_t>(input.tellg());
}

std::string resolve_input_path(int argc, char* argv[]) {
    if (argc >= 2 && file_exists(argv[1])) {
        return argv[1];
    }

    const char* const candidates[] = {
        "enwiki-20231120-abstract1.xml",
        "..\\enwiki-20231120-abstract1.xml",
        "../enwiki-20231120-abstract1.xml"
    };

    for (std::size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); ++i) {
        if (file_exists(candidates[i])) {
            return candidates[i];
        }
    }

    throw std::runtime_error(
        "Cannot find enwiki-20231120-abstract1.xml. Pass the file path as argv[1].");
}

unsigned int resolve_max_threads(int argc, char* argv[], unsigned int hardware_threads) {
    if (hardware_threads == 0) {
        hardware_threads = 1;
    }

    if (argc < 3) {
        return hardware_threads;
    }

    const long value = std::strtol(argv[2], 0, 10);
    if (value <= 0) {
        throw std::runtime_error("argv[2] must be a positive integer for max threads.");
    }

    return std::min(static_cast<unsigned int>(value), hardware_threads);
}

template <typename Counter>
BenchmarkResult benchmark_unchecked(const std::string& name,
                                    unsigned int thread_count,
                                    std::uint64_t file_size,
                                    Counter counter) {
    const std::chrono::steady_clock::time_point start =
        std::chrono::steady_clock::now();
    const std::uint64_t count = counter();
    const std::chrono::steady_clock::time_point end =
        std::chrono::steady_clock::now();

    const double elapsed_ms =
        std::chrono::duration<double, std::milli>(end - start).count();
    const double gib =
        static_cast<double>(file_size) / (1024.0 * 1024.0 * 1024.0);
    const double gib_per_sec = gib / (elapsed_ms / 1000.0);

    BenchmarkResult result;
    result.name = name;
    result.thread_count = thread_count;
    result.count = count;
    result.elapsed_ms = elapsed_ms;
    result.gib_per_sec = gib_per_sec;
    return result;
}

template <typename Counter>
BenchmarkResult benchmark_checked(const std::string& name,
                                  unsigned int thread_count,
                                  std::uint64_t file_size,
                                  std::uint64_t expected_count,
                                  Counter counter) {
    BenchmarkResult result =
        benchmark_unchecked(name, thread_count, file_size, counter);

    if (result.count != expected_count) {
        throw std::runtime_error("Validation failed: counted value mismatch.");
    }

    return result;
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        const std::string input_path = resolve_input_path(argc, argv);
        const panda_count::CpuInfo cpu_info = panda_count::detect_cpu_info();
        const unsigned int max_threads =
            resolve_max_threads(argc, argv, cpu_info.physical_cores);
        const std::uint64_t file_size = get_file_size_bytes(input_path);

        std::cout << "Input file: " << input_path << '\n';
        std::cout << "File size: " << file_size << " bytes\n";
        std::cout << "Pattern: " << panda_count::pattern_text() << '\n';
        std::cout << "Pattern size: " << panda_count::pattern_size() << '\n';
        std::cout << "CPU physical cores: " << cpu_info.physical_cores << '\n';
        std::cout << "CPU logical threads: " << cpu_info.logical_threads << '\n';
        std::cout << "Timing scope: open file + map file + count\n";
        std::cout << "Note: OS file cache is not forcibly cleared between runs.\n";
        std::cout << "Benchmark thread range: 1.." << max_threads << "\n\n";

        std::vector<BenchmarkResult> results;
        results.reserve(static_cast<std::size_t>(max_threads) + 1);

        results.push_back(benchmark_unchecked("Single-thread direct", 0, file_size,
                                              [input_path]() {
                                                  panda_count::FileView file_view(input_path);
                                                  return panda_count::count_panda_single_thread(
                                                      file_view.data(), file_view.size());
                                              }));
        const std::uint64_t expected_count = results.front().count;

        for (unsigned int threads = 1; threads <= max_threads; ++threads) {
            results.push_back(
                benchmark_checked("Multi-thread mapped", threads, file_size, expected_count,
                                  [input_path, threads]() {
                                      panda_count::FileView file_view(input_path);
                                      return panda_count::count_panda_multi_thread(
                                          file_view.data(), file_view.size(), threads);
                                  }));
        }

        std::cout << std::left << std::setw(24) << "Mode"
                  << std::setw(10) << "Threads"
                  << std::setw(16) << "Count"
                  << std::setw(16) << "Time(ms)"
                  << "GiB/s\n";
        std::cout << std::string(76, '-') << '\n';

        for (std::size_t i = 0; i < results.size(); ++i) {
            const BenchmarkResult& result = results[i];
            const std::string thread_text =
                (result.thread_count == 0) ? "-" : std::to_string(result.thread_count);
            const std::string label =
                (result.thread_count == 0)
                    ? result.name
                    : result.name + "(" + thread_text + ")";

            std::cout << std::left << std::setw(24) << label
                      << std::setw(10) << thread_text
                      << std::setw(16) << result.count
                      << std::setw(16) << std::fixed << std::setprecision(3)
                      << result.elapsed_ms
                      << std::fixed << std::setprecision(3)
                      << result.gib_per_sec << '\n';
        }

        const std::vector<BenchmarkResult>::const_iterator fastest =
            std::min_element(results.begin(), results.end(),
                             [](const BenchmarkResult& left,
                                const BenchmarkResult& right) {
                                 return left.elapsed_ms < right.elapsed_ms;
                             });

        std::cout << "\nFastest mode: " << fastest->name;
        if (fastest->thread_count != 0) {
            std::cout << "(" << fastest->thread_count << ")";
        }
        std::cout << ", count = " << fastest->count
                  << ", time = " << std::fixed << std::setprecision(3)
                  << fastest->elapsed_ms << " ms"
                  << ", throughput = " << fastest->gib_per_sec << " GiB/s\n";

        panda_count::FileView offset_view(input_path);
        const panda_count::ScanSummary offsets =
            panda_count::scan_panda_single_thread(offset_view.data(), offset_view.size(), 20);

        std::cout << "\nFirst " << offsets.first_offsets.size()
                  << " match offsets (bytes, collected after timed comparison):\n";
        for (std::size_t i = 0; i < offsets.first_offsets.size(); ++i) {
            std::cout << std::setw(2) << (i + 1) << ": "
                      << offsets.first_offsets[i] << '\n';
        }
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << std::endl;
        return 1;
    }

    return 0;
}
