#include "GeocodingEngine.hpp"
#include "geocode_point.hpp"
#include "multithread.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <pthread.h>
#include <filesystem>

namespace fs = std::filesystem;

namespace {
int NumWorkers = 1;

void print_usage(const char* prog) {
    std::cerr << "Usage: " << prog
              << " <input_csv> <output_csv> [num_workers]\n";
} // namespace
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        print_usage(argv[0]);
        return 1;
    }

    if (argc >= 4) {
        int num_workers = std::stoi(argv[3]);
        if (num_workers > 0) {
            NumWorkers = num_workers;
        }
    }

    // Check if input file exists
    if (!fs::exists(argv[1])) {
        std::cerr << "Input file does not exist: " << argv[1] << std::endl;
        return 1;
    }

    // Check if output file already exists
    if (fs::exists(argv[2])) {
        std::cerr << "Output file already exists: " << argv[2] << std::endl;
        return 1;
    }

    using clock = std::chrono::steady_clock;
    using ms_double = std::chrono::duration<double, std::milli>;

    GeocodingEngine engine;
    if (!engine.initialize("data/toronto_centreline.gpkg", "data/address_points.gpkg")) {
        std::cerr << "Failed to initialize GeocodingEngine.\n";
        return 1;
    }

    // CSVReader reader("data/parking_ticket_example/clean_untouched/Parking_Tags_Data_2008_clean_utf8.csv");
    // CSVWriter writer("data/parking_ticket_example/Parking_Tags_Data_2008_geocoded_DONE.csv");
    CSVReader reader(argv[1]);
    CSVWriter writer(argv[2]);

    const auto Start = clock::now();

    csv_writer_info writerData{};
    writerData.writer = &writer;
    writerData.thread_id = NumWorkers;



    geocode_worker threadData[NumWorkers]{};
    pthread_t threads[NumWorkers]{};
    int created = 0;
    for (; created < NumWorkers; ++created) {
        threadData[created].engine = &engine;
        threadData[created].reader = &reader;
        threadData[created].writer = &writer;
        threadData[created].thread_id = created;

        if (pthread_create(&threads[created], nullptr, geocode_address_worker, &threadData[created]) != 0) {
            std::cerr << "Failed to create worker thread " << created << "\n";
            break;
        }
    }
    pthread_t writerThread{};
    if (pthread_create(&writerThread, nullptr, csv_writer_worker, &writerData) != 0) {
        std::cerr << "Failed to create writer thread\n";
        return 1;
    }
    for (int i = 0; i < created; ++i) {
        pthread_join(threads[i], nullptr);
    }

    writer.markDone();
    pthread_join(writerThread, nullptr);

    const auto End = clock::now();
    const double Ms = ms_double(End - Start).count();
    std::cout << "Total pipeline time (read + geocode + write): "
              << std::fixed << std::setprecision(4) << Ms << " ms\n";

    return (created == NumWorkers) ? 0 : 1;
}