#include <iostream>

#include "GeocodingEngine.hpp"
#include "geocode_point.hpp"
#include "parse_address.hpp"

void* geocode_address_worker(void* arg) {
    geocode_worker* worker = static_cast<geocode_worker*>(arg);
    GeocodingEngine* engine = worker->engine;
    CSVReader* reader = worker->reader;
    CSVWriter* writer = worker->writer;

    while (true) {
        CSVReader::csv_chunk chunk = reader->readChunk();
        if (chunk.data.empty()) {
            break; // No more data to read
        }
        CSVWriter::csv_wrtite_chunk write_chunk;
        for (const auto& row : chunk.data) {
            std::string address = row[0]; // Assuming the address is in the first column
            std::string geocoded_address = engine->geocode(address);
            std::vector<std::string> new_row = row; // Copy original row
            new_row.push_back(geocoded_address); // Append geocoded address
            write_chunk.data.push_back(new_row);
        }
        write_chunk.start_row = chunk.start_row;
        write_chunk.end_row = chunk.end_row;
        write_chunk.chunk_id = chunk.chunk_id;
        writer->queueChunk(write_chunk);
    }
    return nullptr;
}

void* csv_writer_worker(void* arg) {
    csv_writer_worker* worker = static_cast<csv_writer_worker*>(arg);
    CSVWriter* writer = worker->writer;

    while (true) {
        CSVWriter::csv_wrtite_chunk write_chunk = writer->dequeueChunk();
        if (write_chunk.data.empty()) {
            break; // No more data to write
        }
        writer->writeChunk(write_chunk.data, write_chunk.start_row, write_chunk.end_row, write_chunk.chunk_id);
    }
    return nullptr;    
}

