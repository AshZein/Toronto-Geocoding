// src/pipeline.cpp
#include "pipeline.hpp"

#include "CSVReader.hpp"
#include "CSVWriter.hpp"
#include "GeocodingEngine.hpp"
#include "multithread.hpp"

#include <pthread.h>
#include <stdexcept>
#include <vector>

#include <iostream> // TEMMMMMMPPPPP

bool run_geocoding_pipeline(const PipelineOptions& opts) {
    if (opts.num_workers <= 0) {
        throw std::invalid_argument("num_workers must be > 0");
    }

    GeocodingEngine engine;
    if (!engine.initialize(opts.centreline_gpkg, opts.address_gpkg)) {
        return false;
    }

    CSVReader reader(opts.input_csv);
    CSVWriter writer(opts.output_csv);

    csv_writer_info writer_info{};
    writer_info.writer = &writer;
    writer_info.thread_id = opts.num_workers;

    // write csv header
    std::vector<std::string> header = reader.readLine();
    if (!header.empty()) {
        header.push_back("longitude");
        header.push_back("latitude");
        writer.writeLine(header);
    }
    

    std::vector<pthread_t> workers(static_cast<size_t>(opts.num_workers), 0);
    std::vector<geocode_worker> worker_args(static_cast<size_t>(opts.num_workers));

    int started_workers = 0;
    for (int i = 0; i < opts.num_workers; ++i) {
        geocode_worker& args = worker_args[static_cast<size_t>(i)];
        args.thread_id = i;
        args.engine = &engine;
        args.reader = &reader;
        args.writer = &writer;
        args.primary_key_column_index = opts.primary_key_col;
        args.secondary_key_column_index = opts.secondary_key_col;

        if (pthread_create(&workers[static_cast<size_t>(i)], nullptr, geocode_address_worker, &args) != 0) {
            break;
        }
        ++started_workers;
    }

    // Start the CSV writer thread
    pthread_t writer_thread{};
    if (pthread_create(&writer_thread, nullptr, csv_writer_worker, &writer_info) != 0) {
        return false;
    }

    for (int i = 0; i < started_workers; ++i) {
        pthread_join(workers[static_cast<size_t>(i)], nullptr);
    }

    writer.markDone();
    pthread_join(writer_thread, nullptr);
    writer.flush();
    return true;
}