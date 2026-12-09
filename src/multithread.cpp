#include <iostream>

#include "parse_address.hpp"
#include "multithread.hpp"
#include "CSVReader.hpp"
#include "CSVWriter.hpp"
#include "GeocodingEngine.hpp"
#include "geocode_point.hpp"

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
            std::string address = row[worker->primary_key_column_index]; // Assuming the address is in the first column
            std::pair<double, double> geocoded_address;
            if (worker->secondary_key_column_index == -1) {
                geocoded_address = geocode_address(address, *engine); // Geocode the address
            }else{
                geocoded_address = geocode_address(address, *engine); // place holder for when dual address geocoding is implemented
            }

            std::vector<std::string> new_row = row; // Copy original row
            new_row.push_back(std::to_string(geocoded_address.first) + "," + std::to_string(geocoded_address.second)); // Append geocoded address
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
    csv_writer_info* worker = static_cast<csv_writer_info*>(arg);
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

