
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

        CSVWriter(const std::string& filename, char delimiter = ',', std::ios::openmode mode = std::ios::out);
        void queueChunk(const csv_write_chunk& chunk);
        csv_write_chunk dequeueChunk();
        void markDone();
        void writeChunk(const std::vector<std::vector<std::string>>& data, int start_row, int end_row, int chunk_id);
        void writeLine(const std::vector<std::string>& line);
    private:
        std::string filename_;
        char delimiter_;
        std::mutex mutex_;
        std::condition_variable queue_condition_;
        int current_chunk_id_;
        int max_queue_size_;
        bool producers_done_ = false;
        std::map<int, CSVWriter::csv_write_chunk> chunk_write_queue_; // Map to hold file streams for each chunk
        std::ios::openmode mode;
   
};