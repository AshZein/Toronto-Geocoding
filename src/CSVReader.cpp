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
    // Constructor implementation
    std::ifstream file(filename_);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename_ << std::endl;
        return;
    }
    // Count the number of lines in the file
    std::string line;
    while (std::getline(file, line)) {
        line_count_++;
    }
    file.close();
    file_.open(filename_);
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
CSVReader::csv_chunk CSVReader::readChunk(){
    std::lock_guard<std::mutex> lock(mutex_);

    CSVReader::csv_chunk chunk;
    std::vector<std::vector<std::string>>* chunk_data = &chunk.data;

    std::ifstream file(filename_);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename_ << std::endl;
        return chunk;
    }

    while (current_line_ < line_count_ && chunk_data->size() < chunk_size_) {
        std::string line;
        if (!std::getline(file, line)) {
            break; // End of file or error
        }

        strip_line_endings(line);

        std::vector<std::string> row;
        std::string cell;
        std::istringstream lineStream(line);
        while (std::getline(lineStream, cell, delimiter_)) {
            row.push_back(cell);
        }
        chunk_data->push_back(row);
        current_line_++;
    } 
    chunk.start_row = current_line_ - chunk_data->size();
    chunk.end_row = current_line_ - 1;
    chunk.chunk_id = chunk_id_++;
    return chunk;
}
