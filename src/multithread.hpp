struct worker_task {
    std::vector<std::vector<std::string>> data;
    int start_row;
    int end_row;
    int chunk_id;
};

void* geocode_address_worker(void* arg);
void* csv_writer_worker(void* arg);