#include "CSVWriter.hpp"
#include <iostream>



CSVWriter::CSVWriter(const std::string& filename, char delimiter)
    : filename_(filename), delimiter_(delimiter), current_chunk_id_(0) {
    // Constructor implementation
    file_.open(filename_, std::ios::app);
    if (!file_.is_open()) {
        std::cerr << "Error opening file: " << filename_ << std::endl;
        return;
    }
}

void CSVWriter::queueChunk(const csv_write_chunk& chunk) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        chunk_write_queue_[chunk.chunk_id] = chunk;
    }
    queue_condition_.notify_one();
}

CSVWriter::csv_write_chunk CSVWriter::dequeueChunk() {
    std::unique_lock<std::mutex> lock(mutex_);
    queue_condition_.wait(lock, [this] {
        return chunk_write_queue_.contains(current_chunk_id_) || producers_done_;
    });

    auto it = chunk_write_queue_.find(current_chunk_id_);
    if (it == chunk_write_queue_.end()) {
        return csv_write_chunk();
    }
    csv_write_chunk chunk = it->second;
    chunk_write_queue_.erase(it);
    current_chunk_id_++;
    return chunk;
}

void CSVWriter::markDone() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        producers_done_ = true;
    }
    queue_condition_.notify_all();
}

void CSVWriter::writeChunk(const std::vector<std::vector<std::string>>& data) {
    // Implementation for writing a chunk
    for (const auto& row : data) {
        for (size_t i = 0; i < row.size(); ++i) {
            file_ << row[i];
            if (i < row.size() - 1) {
                file_ << delimiter_;
            }
        }
        file_ << '\n';
    }
}

void CSVWriter::writeLine(const std::vector<std::string>& line) {
    for (size_t i = 0; i < line.size(); ++i) {
        file_ << line[i];
        if (i < line.size() - 1) {
            file_ << delimiter_;
        }
    }
    file_ << '\n';
}

void CSVWriter::flush() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!file_.is_open()) {
        std::cerr << "Error: output file stream is not open: " << filename_ << std::endl;
        return;
    }
    file_.flush();
    if (file_.fail()) {
        std::cerr << "Error flushing output file: " << filename_ << std::endl;
    }
}