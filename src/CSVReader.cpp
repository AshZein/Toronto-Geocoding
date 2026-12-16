#include "CSVReader.hpp"
#include <iostream>
#include <vector>
#include <mutex>
#include <fstream>
#include <sstream>

inline void strip_line_endings(std::string& line) {
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
        line.pop_back();
    }
}

CSVReader::CSVReader(const std::string& filename, char delimiter)
    : filename_(filename), delimiter_(delimiter), current_line_(0), line_count_(0), chunk_size_(1000), chunk_id_(0) {
    file_.open(filename_);
    if (!file_.is_open()) {
        std::cerr << "Error opening file: " << filename_ << std::endl;
        return;
    }
}

std::vector<std::vector<std::string>> CSVReader::readAll() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::vector<std::string>> rows;
    std::ifstream file(filename_);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename_ << std::endl;
        return rows;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::vector<std::string> row;
        std::istringstream line_stream(line);
        std::string cell;
        while (std::getline(line_stream, cell, delimiter_)) {
            row.push_back(cell);
        }
        rows.push_back(std::move(row));
    }
    return rows;
}
/* 
 * Reads a chunk of data from the CSV file.
 * Returns a vector of vectors of strings, where each inner vector represents a row in the CSV file.
 * Each item in the inner vector represents a cell in that row.
 * Example [["column1_row1", "column2_row1"], ["column1_row2", "column2_row2"]]
*/
CSVReader::csv_chunk CSVReader::readChunk() {
    std::lock_guard<std::mutex> lock(mutex_);

    CSVReader::csv_chunk chunk;
    chunk.chunk_id = chunk_id_++;
    chunk.start_row = current_line_;

    if (!file_.is_open()) {
        std::cerr << "Error opening file: " << filename_ << std::endl;
        chunk.end_row = chunk.start_row;
        return chunk;
    }

    chunk.data.reserve(chunk_size_);

    std::string line;
    while (chunk.data.size() < chunk_size_ && std::getline(file_, line)) {
        strip_line_endings(line);

        std::vector<std::string> row;
        size_t start = 0;
        while (true) {
            size_t pos = line.find(delimiter_, start);
            if (pos == std::string::npos) {
                row.emplace_back(line.substr(start));
                break;
            }
            row.emplace_back(line.substr(start, pos - start));
            start = pos + 1;
        }

        chunk.data.push_back(std::move(row));
        current_line_++;
    }

    chunk.end_row = chunk.data.empty() ? chunk.start_row : (current_line_ - 1);
    return chunk;
}

std::vector<std::string> CSVReader::readLine(){
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> row;
    std::string line;
    if (std::getline(file_, line)) {
        strip_line_endings(line);
        size_t start = 0;
        while (true) {
            size_t pos = line.find(delimiter_, start);
            if (pos == std::string::npos) {
                row.emplace_back(line.substr(start));
                break;
            }
            row.emplace_back(line.substr(start, pos - start));
            start = pos + 1;
        }
        current_line_++;
    }
    return row;
}