#pragma once

#include "GeocodingEngine.hpp"
#include "CSVReader.hpp"
#include "CSVWriter.hpp"

struct geocode_worker{
    int thread_id;
    GeocodingEngine* engine;
    CSVReader* reader;
    CSVWriter* writer;
    int primary_key_column_index = 0; // Default to the first column
    int secondary_key_column_index = -1; // Default to -1 (not used)
};

struct csv_writer_info{
    int thread_id;
    CSVWriter* writer;
};

struct worker_task {
    std::vector<std::vector<std::string>> data;
    int start_row;
    int end_row;
    int chunk_id;
};

void* geocode_address_worker(void* arg);
void* csv_writer_worker(void* arg);