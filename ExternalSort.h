#ifndef EXTERNAL_SORT_EXTERNAL_SORT_HPP
#define EXTERNAL_SORT_EXTERNAL_SORT_HPP

#include <cstddef>
#include <string>
#include <vector>

class ExternalSorter {
public:
    static void sort_file(const std::string& input_path,
        const std::string& output_path,
        size_t max_elements_in_memory,
        const std::string& temp_directory = "");

private:
    static std::vector<std::string> create_sorted_runs(const std::string& input_path,
        size_t max_elements_in_memory,
        const std::string& temp_directory);
    static void merge_runs(const std::vector<std::string>& run_files,
        const std::string& output_path);
    static void write_run(const std::vector<long long>& values,
        const std::string& path);
    static void remove_files(const std::vector<std::string>& paths);
};

#endif
