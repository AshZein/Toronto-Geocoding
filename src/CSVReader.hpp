#pragma once
#include <cstddef>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

class CSVReader {
    public:
        struct csv_chunk {
            std::vector<std::vector<std::string>> data;
            int start_row = 0;
            int end_row = -1;
            int chunk_id = 0;
        };

    private:
        size_t chunk_size_;
        int current_line_;
        int chunk_id_;
        char delimiter_;
        std::string filename_;
        std::ifstream file_;
        int line_count_;
        std::mutex mutex_;
        
    public:
        CSVReader(const std::string& filename, char delimiter = ',');
        std::vector<std::vector<std::string>> readAll();
        csv_chunk readChunk();
        std::vector<std::string> readLine();
};