
#include <vector>
#include <mutex>
#include <fstream>
#include <sstream>
#include <map>
#pragma once

class CSVWriter {
    private:
        std::string filename_;
        char delimiter_;
        std::mutex mutex_;
        int current_chunk_id_;
        int max_queue_size_;
        std::map<int, CSVWriter::csv_wrtite_chunk> chunk_write_queue_; // Map to hold file streams for each chunk
    public:
        struct csv_wrtite_chunk {
            std::vector<std::vector<std::string>> data;
            int start_row;
            int end_row;
            int chunk_id;
        };

        CSVWriter(const std::string& filename, char delimiter = ',');
        void queueChunk (const std::vector<CSVWriter::csv_wrtite_chunk>& chunk);
        CSVWriter::csv_write_chunk CSVWriter::dequeueChunk();
        void writeChunk(const std::vector<std::vector<std::string>>& data, int start_row, int end_row, int chunk_id);
};