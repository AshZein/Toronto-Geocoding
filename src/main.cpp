#include "GeocodingEngine.hpp"
#include "geocode_point.hpp"
#include "multithread.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <pthread.h>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace fs = std::filesystem;

namespace {

struct CliConfig {
    fs::path input_csv;
    fs::path output_csv;
    std::string primary_key;
    std::string secondary_key;
    int primary_key_col = -1;
    int secondary_key_col = -1;
    int num_workers = 1;
    bool ok = false;
};

void print_usage(const char* prog) {
    std::cerr << "Usage: " << prog
              << " <input_csv> <output_csv> <primary_key> [-s <secondary_key>] [-t <num_workers>]\n";
}

int find_csv_column_index(const fs::path& filepath, std::string_view key) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filepath << '\n';
        return -1;
    }

    std::string header_line;
    if (!std::getline(file, header_line)) {
        std::cerr << "Error reading header from file: " << filepath << '\n';
        return -1;
    }
    if (!header_line.empty() && header_line.back() == '\r') {
        header_line.pop_back();
    }

    std::stringstream ss(header_line);
    std::string column;
    int col_index = 0;
    while (std::getline(ss, column, ',')) {
        if (!column.empty() && column.front() == '"' && column.back() == '"' && column.size() >= 2) {
            column = column.substr(1, column.size() - 2);
        }
        if (column == key) {
            return col_index;
        }
        ++col_index;
    }

    std::cerr << "Key '" << key << "' not found in header of file: " << filepath << '\n';
    return -1;
}

CliConfig parse_and_validate_args(int argc, char* argv[]) {
    CliConfig cfg;

    if (argc < 4) {
        print_usage(argv[0]);
        return cfg;
    }

    cfg.input_csv = argv[1];
    cfg.output_csv = argv[2];
    cfg.primary_key = argv[3];

    for (int i = 4; i < argc; ++i) {
        const std::string_view flag = argv[i];
        if (flag == "-s") {
            if (i + 1 >= argc) {
                std::cerr << "Missing value after -s\n";
                print_usage(argv[0]);
                return {};
            }
            cfg.secondary_key = argv[++i];
        } else if (flag == "-t") {
            if (i + 1 >= argc) {
                std::cerr << "Missing value after -t\n";
                print_usage(argv[0]);
                return {};
            }
            try {
                int parsed_workers = std::stoi(argv[++i]);
                if (parsed_workers <= 0) {
                    std::cerr << "Worker count must be greater than 0\n";
                    return {};
                }
                cfg.num_workers = parsed_workers;
            } catch (const std::exception&) {
                std::cerr << "Invalid worker count: " << argv[i] << '\n';
                return {};
            }
        } else {
            std::cerr << "Unknown or misplaced argument: " << flag << '\n';
            print_usage(argv[0]);
            return {};
        }
    }

    std::error_code ec;
    if (!fs::exists(cfg.input_csv, ec) || !fs::is_regular_file(cfg.input_csv, ec)) {
        std::cerr << "Input file does not exist or is not a regular file: " << cfg.input_csv << '\n';
        return {};
    }

    if (fs::exists(cfg.output_csv, ec)) {
        std::cerr << "Output file already exists: " << cfg.output_csv << '\n';
        return {};
    }

    const fs::path out_parent = cfg.output_csv.parent_path();
    if (!out_parent.empty() && !fs::exists(out_parent, ec)) {
        std::cerr << "Output directory does not exist: " << out_parent << '\n';
        return {};
    }

    cfg.primary_key_col = find_csv_column_index(cfg.input_csv, cfg.primary_key);
    if (cfg.primary_key_col < 0) {
        return {};
    }

    if (!cfg.secondary_key.empty()) {
        cfg.secondary_key_col = find_csv_column_index(cfg.input_csv, cfg.secondary_key);
        if (cfg.secondary_key_col < 0) {
            return {};
        }
    }

    cfg.ok = true;
    return cfg;
}

} // namespace

int main(int argc, char* argv[]) {
    using clock = std::chrono::steady_clock;
    using ms_double = std::chrono::duration<double, std::milli>;

    const CliConfig cfg = parse_and_validate_args(argc, argv);
    if (!cfg.ok) {
        return 1;
    }

    GeocodingEngine engine;
    if (!engine.initialize("data/toronto_centreline.gpkg", "data/address_points.gpkg")) {
        std::cerr << "Failed to initialize GeocodingEngine.\n";
        return 1;
    }

    CSVReader reader(cfg.input_csv.string());
    CSVWriter writer(cfg.output_csv.string());

    const auto start = clock::now();

    csv_writer_info writerData{};
    writerData.writer = &writer;
    writerData.thread_id = cfg.num_workers;

    std::vector<geocode_worker> threadData(static_cast<std::size_t>(cfg.num_workers));
    std::vector<pthread_t> threads(static_cast<std::size_t>(cfg.num_workers), 0);

    int created = 0;
    for (; created < cfg.num_workers; ++created) {
        threadData[created].engine = &engine;
        threadData[created].reader = &reader;
        threadData[created].writer = &writer;
        threadData[created].thread_id = created;
        threadData[created].primary_key_column_index = cfg.primary_key_col;
        threadData[created].secondary_key_column_index = cfg.secondary_key_col;

        if (pthread_create(&threads[created], nullptr, geocode_address_worker, &threadData[created]) != 0) {
            std::cerr << "Failed to create worker thread " << created << '\n';
            break;
        }
    }

    pthread_t writerThread{};
    const bool writer_created =
        (pthread_create(&writerThread, nullptr, csv_writer_worker, &writerData) == 0);
    if (!writer_created) {
        std::cerr << "Failed to create writer thread\n";
    }

    for (int i = 0; i < created; ++i) {
        pthread_join(threads[i], nullptr);
    }

    writer.markDone();
    if (writer_created) {
        pthread_join(writerThread, nullptr);
    }

    const auto end = clock::now();
    const double ms = ms_double(end - start).count();
    std::cout << "Total pipeline time (read + geocode + write): "
              << std::fixed << std::setprecision(4) << ms << " ms\n";

    return (created == cfg.num_workers && writer_created) ? 0 : 1;
}

// int main(int argc, char* argv[]) {
//     using clock = std::chrono::steady_clock;
//     using ms_double = std::chrono::duration<double, std::milli>;

//     const CliConfig cfg = parse_and_validate_args(argc, argv);
//     if (!cfg.ok) {
//         return 1;
//     }

//     GeocodingEngine engine;
//     if (!engine.initialize("data/toronto_centreline.gpkg", "data/address_points.gpkg")) {
//         std::cerr << "Failed to initialize GeocodingEngine.\n";
//         return 1;
//     }

//     // CSVReader reader("data/parking_ticket_example/clean_untouched/Parking_Tags_Data_2008_clean_utf8.csv");
//     // CSVWriter writer("data/parking_ticket_example/Parking_Tags_Data_2008_geocoded_DONE.csv");
//     CSVReader reader(cfg.input_csv.string());
//     CSVWriter writer(cfg.output_csv.string());

//     const auto Start = clock::now();

//     csv_writer_info writerData{};
//     writerData.writer = &writer;
//     writerData.thread_id = NumWorkers;



//     geocode_worker threadData[NumWorkers]{};
//     pthread_t threads[NumWorkers]{};
//     int created = 0;
//     for (; created < NumWorkers; ++created) {
//         threadData[created].engine = &engine;
//         threadData[created].reader = &reader;
//         threadData[created].writer = &writer;
//         threadData[created].thread_id = created;
//         threadData[created].primary_key_column_index = cfg.primary_key_col;
//         threadData[created].secondary_key_column_index = cfg.secondary_key_col;

//         if (pthread_create(&threads[created], nullptr, geocode_address_worker, &threadData[created]) != 0) {
//             std::cerr << "Failed to create worker thread " << created << "\n";
//             break;
//         }
//     }
//     pthread_t writerThread{};
//     if (pthread_create(&writerThread, nullptr, csv_writer_worker, &writerData) != 0) {
//         std::cerr << "Failed to create writer thread\n";
//         return 1;
//     }
//     for (int i = 0; i < created; ++i) {
//         pthread_join(threads[i], nullptr);
//     }

//     writer.markDone();
//     pthread_join(writerThread, nullptr);

//     const auto End = clock::now();
//     const double Ms = ms_double(End - Start).count();
//     std::cout << "Total pipeline time (read + geocode + write): "
//               << std::fixed << std::setprecision(4) << Ms << " ms\n";

//     return (created == cfg.num_workers && writerThread) ? 0 : 1;
// }