#pragma once

class CSVWriter {
    private:
        std::string filename_;
        char delimiter_;
        std::mutex mutex_;
        int current_chunk_id_;
        int max_queue_size_;
        std::map<int, std::ofstream> chunk_files_queue_; // Map to hold file streams for each chunk
    public:
        CSVWriter(const std::string& filename, char delimiter = ',');
        void writeChunk(const std::vector<std::vector<std::string>>& data, int start_row, int end_row, int chunk_id);
}