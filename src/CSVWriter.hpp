
#pragma once
#include <map>
#include <condition_variable>
#include <mutex>
#include <string>
#include <vector>
#include <fstream>

class CSVWriter {
     public:
        struct csv_write_chunk {
            std::vector<std::vector<std::string>> data;
            int start_row = 0;
            int end_row = -1;
            int chunk_id = 0;
        };
        using csv_wrtite_chunk = csv_write_chunk;

        CSVWriter(const std::string& filename, char delimiter = ',');
        void queueChunk(const csv_write_chunk& chunk);
        csv_write_chunk dequeueChunk();
        void markDone();
        void writeChunk(const std::vector<std::vector<std::string>>& data);
        void writeLine(const std::vector<std::string>& line);
        void flush();
    private:
        std::string filename_;
        std::ofstream file_;
        char delimiter_;
        std::mutex mutex_;
        std::condition_variable queue_condition_;
        int current_chunk_id_;
        bool producers_done_ = false;
        std::map<int, CSVWriter::csv_write_chunk> chunk_write_queue_; // Map to hold file streams for each chunk
};