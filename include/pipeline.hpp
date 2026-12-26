// include/pipeline.hpp
#pragma once

#include <string>

struct PipelineOptions {
    std::string centreline_gpkg;
    std::string address_gpkg;
    std::string input_csv;
    std::string output_csv;
    int primary_key_col = 0;
    int secondary_key_col = -1;
    int num_workers = 4;
    size_t chunk_size = 4096;
};

bool run_geocoding_pipeline(const PipelineOptions& opts);