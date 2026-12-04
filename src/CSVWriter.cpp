#include "CSVWriter.hpp"
#include <iostream>
#include <vector>
#include <mutex>
#include <fstream>
#include <sstream>

CSVWriter::CSVWriter(const std::string& filename, char delimiter)
    : filename_(filename), delimiter_(delimiter), current_chunk_id_(0), max_queue_size_(10) {
    // Constructor implementation
}

void CSVWriter::queueChunk (const CSVWriter::csv_wrtite_chunk& chunk) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (chunk_write_queue_.size() >= max_queue_size_) {
        continue; // Skip adding the chunk if the queue is full
    }
   chunk_write_queue_[chunk.chunk_id] =  chunk;
}

CSVWriter::csv_write_chunk CSVWriter::dequeueChunk() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (chunk_write_queue_[current_chunk_id_].data.empty()) {
        return CSVWriter::csv_write_chunk(); // Return an empty chunk if the queue is empty
    }
    CSVWriter::csv_write_chunk chunk = chunk_write_queue_[current_chunk_id_];
    chunk_write_queue_.erase(current_chunk_id_); // Remove the chunk from the queue
    current_chunk_id_++;
    return chunk;
}

void writeChunk(const std::vector<std::vector<std::string>>& data, int start_row, int end_row, int chunk_id){
    std::lock_guard<std::mutex> lock(mutex_);
    // Implementation for writing a chunk
    std::ofstream file(filename_, std::ios::app); // Open in append mode
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename_ << std::endl;
        return;
    }

    for (const auto& row : data) {
        for (size_t i = 0; i < row.size(); ++i) {
            file << row[i];
            if (i < row.size() - 1) {
                file << delimiter_;
            }
        }
        file << '\n';
    }
    file.close();
}

