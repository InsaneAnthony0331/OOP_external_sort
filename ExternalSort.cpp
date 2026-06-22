#include "ExternalSort.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <queue>
#include <stdexcept>
#include <system_error>

namespace {

    struct QueueItem {
        long long value;
        size_t run_index;
    };

    struct QueueItemGreater {
        bool operator()(const QueueItem& left, const QueueItem& right) const {
            return left.value > right.value;
        }
    };

    std::string make_run_path(const std::string& temp_directory, size_t index) {
        namespace fs = std::filesystem;

        const fs::path directory = temp_directory.empty()
            ? fs::temp_directory_path()
            : fs::path(temp_directory);
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        const fs::path file_name = "external_sort_run_" + std::to_string(stamp)
            + "_" + std::to_string(index) + ".tmp";

        return (directory / file_name).string();
    }

}

void ExternalSorter::sort_file(const std::string& input_path,
    const std::string& output_path,
    size_t max_elements_in_memory,
    const std::string& temp_directory) {
    if (max_elements_in_memory == 0) {
        throw std::invalid_argument("Memory limit must be greater than zero");
    }

    std::vector<std::string> run_files;
    try {
        run_files = create_sorted_runs(input_path, max_elements_in_memory, temp_directory);
        merge_runs(run_files, output_path);
        remove_files(run_files);
    }
    catch (...) {
        remove_files(run_files);
        throw;
    }
}

std::vector<std::string> ExternalSorter::create_sorted_runs(const std::string& input_path,
    size_t max_elements_in_memory,
    const std::string& temp_directory) {
    std::ifstream input(input_path);
    if (!input) {
        throw std::runtime_error("Cannot open input file");
    }

    std::vector<std::string> run_files;
    std::vector<long long> buffer;
    buffer.reserve(max_elements_in_memory);

    try {
        long long value = 0;
        while (input >> value) {
            buffer.push_back(value);
            if (buffer.size() == max_elements_in_memory) {
                std::sort(buffer.begin(), buffer.end());
                const std::string run_path = make_run_path(temp_directory, run_files.size());
                write_run(buffer, run_path);
                run_files.push_back(run_path);
                buffer.clear();
            }
        }

        if (!input.eof()) {
            throw std::runtime_error("Input file contains a non-integer token");
        }

        if (!buffer.empty()) {
            std::sort(buffer.begin(), buffer.end());
            const std::string run_path = make_run_path(temp_directory, run_files.size());
            write_run(buffer, run_path);
            run_files.push_back(run_path);
        }
    }
    catch (...) {
        remove_files(run_files);
        throw;
    }

    return run_files;
}

void ExternalSorter::merge_runs(const std::vector<std::string>& run_files,
    const std::string& output_path) {
    std::ofstream output(output_path);
    if (!output) {
        throw std::runtime_error("Cannot open output file");
    }

    if (run_files.empty()) {
        return;
    }

    std::vector<std::ifstream> inputs;
    inputs.reserve(run_files.size());
    for (const std::string& path : run_files) {
        inputs.emplace_back(path);
        if (!inputs.back()) {
            throw std::runtime_error("Cannot open temporary run file");
        }
    }

    std::priority_queue<QueueItem, std::vector<QueueItem>, QueueItemGreater> queue;
    for (size_t i = 0; i < inputs.size(); ++i) {
        long long value = 0;
        if (inputs[i] >> value) {
            queue.push(QueueItem{ value, i });
        }
    }

    while (!queue.empty()) {
        const QueueItem item = queue.top();
        queue.pop();

        output << item.value << '\n';

        long long next_value = 0;
        if (inputs[item.run_index] >> next_value) {
            queue.push(QueueItem{ next_value, item.run_index });
        }
    }
}

void ExternalSorter::write_run(const std::vector<long long>& values,
    const std::string& path) {
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("Cannot create temporary run file");
    }

    for (long long value : values) {
        output << value << '\n';
    }
}

void ExternalSorter::remove_files(const std::vector<std::string>& paths) {
    for (const std::string& path : paths) {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
    }
}
