#include "ExternalSort.h"

#include <cstddef>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

    size_t parse_memory_limit(const std::string& text) {
        if (text.empty()) {
            throw std::invalid_argument("Memory limit is empty");
        }

        size_t result = 0;
        for (char ch : text) {
            if (ch < '0' || ch > '9') {
                throw std::invalid_argument("Memory limit must be a positive integer");
            }
            result = result * 10 + static_cast<size_t>(ch - '0');
        }

        if (result == 0) {
            throw std::invalid_argument("Memory limit must be greater than zero");
        }
        return result;
    }

}

int main(int argc, char* argv[]) {
    std::string input_path;
    std::string output_path;
    std::string memory_limit_text;

    if (argc >= 4) {
        input_path = argv[1];
        output_path = argv[2];
        memory_limit_text = argv[3];
    }
    else {
        std::cout << "Input file: ";
        std::getline(std::cin, input_path);
        std::cout << "Output file: ";
        std::getline(std::cin, output_path);
        std::cout << "Max elements in memory: ";
        std::getline(std::cin, memory_limit_text);
    }

    try {
        const size_t max_elements = parse_memory_limit(memory_limit_text);
        ExternalSorter::sort_file(input_path, output_path, max_elements);
        std::cout << "Sorted numbers written to " << output_path << '\n';
    }
    catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
