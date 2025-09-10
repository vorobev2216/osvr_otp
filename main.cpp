#include "otp.h"
#include <iostream>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <sys/mman.h>
#include <chrono>

int main(int argc, char* argv[]) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    
    ProgramArgs args;
    if (parse_args(argc, argv, args) != 0) {
        return 1;
    }
    
    std::cout << "OTP Cipher - One Time Pad encryption/decryption" << std::endl;
    std::cout << "Input file: " << args.input_file << std::endl;
    std::cout << "Output file: " << args.output_file << std::endl;
    std::cout << "LCG params: x=" << args.lcg_params.x << ", a=" << args.lcg_params.a 
              << ", c=" << args.lcg_params.c << ", m=" << args.lcg_params.m << std::endl;
    
    
    auto file_read_start = std::chrono::high_resolution_clock::now();
    uint8_t* input_data = nullptr;
    size_t file_size = 0;
    
    if (read_file_to_memory(args.input_file, &input_data, &file_size) != 0) {
        return 1;
    }
    
    auto file_read_end = std::chrono::high_resolution_clock::now();
    std::cout << "File size: " << file_size << " bytes" << std::endl;
    
    auto lcg_start = std::chrono::high_resolution_clock::now();
    
    uint8_t* key_data = static_cast<uint8_t*>(malloc(file_size));
    if (!key_data) {
        std::cerr << "Error: Cannot allocate memory for key" << std::endl;
        munmap(input_data, file_size);
        return 1;
    }
    
    LCGContext lcg_ctx;
    lcg_ctx.params = args.lcg_params;
    lcg_ctx.output_buffer = key_data;
    lcg_ctx.buffer_size = file_size;
    
    pthread_t lcg_thread;
    if (pthread_create(&lcg_thread, nullptr, lcg_thread_func, &lcg_ctx) != 0) {
        std::cerr << "ошибка создания потока ЛКГ" << std::endl;
        free(key_data);
        munmap(input_data, file_size);
        return 1;
    }
    
    if (pthread_join(lcg_thread, nullptr) != 0) {
        std::cerr << "ошибка присоединения потока ЛКГ" << std::endl;
        free(key_data);
        munmap(input_data, file_size);
        return 1;
    }
    
    auto lcg_end = std::chrono::high_resolution_clock::now();
    
    
    auto threading_start = std::chrono::high_resolution_clock::now();
    
    int num_workers = get_cpu_count();
    std::cout << "Using " << num_workers << " worker threads" << std::endl;
    
    
    uint8_t* output_data = static_cast<uint8_t*>(malloc(file_size));
    if (!output_data) {
        std::cerr << "ошибка выделения память для результата" << std::endl;
        free(key_data);
        munmap(input_data, file_size);
        return 1;
    }
    
    pthread_barrier_t barrier;
    if (pthread_barrier_init(&barrier, nullptr, num_workers + 1) != 0) {
        std::cerr << "Error: Cannot initialize barrier" << std::endl;
        free(output_data);
        free(key_data);
        munmap(input_data, file_size);
        return 1;
    }
    
    std::vector<pthread_t> workers(num_workers);
    std::vector<WorkerContext> contexts(num_workers);
    
    size_t chunk_size = file_size / num_workers;
    size_t remainder = file_size % num_workers;
    
    for (int i = 0; i < num_workers; i++) {
        contexts[i].barrier = &barrier;
        contexts[i].input_data = input_data;
        contexts[i].key_data = key_data;
        contexts[i].output_data = output_data;
        contexts[i].start_offset = i * chunk_size;
        contexts[i].chunk_size = chunk_size;
        contexts[i].worker_id = i;
        
        if (i == num_workers - 1) {
            contexts[i].chunk_size += remainder;
        }
        
        if (pthread_create(&workers[i], nullptr, worker_thread_func, &contexts[i]) != 0) {
            std::cerr << "Error: Cannot create worker thread " << i << std::endl;
            for (int j = 0; j < i; j++) {
                pthread_cancel(workers[j]);
            }
            pthread_barrier_destroy(&barrier);
            free(output_data);
            free(key_data);
            munmap(input_data, file_size);
            return 1;
        }
    }
    
    int barrier_result = pthread_barrier_wait(&barrier);
    if (barrier_result != 0 && barrier_result != PTHREAD_BARRIER_SERIAL_THREAD) {
        std::cerr << "Error: Main thread barrier wait failed" << std::endl;
    }
    
    for (int i = 0; i < num_workers; i++) {
        if (pthread_join(workers[i], nullptr) != 0) {
            std::cerr << "ошибка присоединения потока воркера " << i << std::endl;
        }
    }
    
    auto threading_end = std::chrono::high_resolution_clock::now();
    
    auto file_write_start = std::chrono::high_resolution_clock::now();
    
    int write_result = write_memory_to_file(args.output_file, output_data, file_size);
    
    auto file_write_end = std::chrono::high_resolution_clock::now();
    
    pthread_barrier_destroy(&barrier);
    free(output_data);
    free(key_data);
    munmap(input_data, file_size);
    
    auto end_time = std::chrono::high_resolution_clock::now();
    
    if (write_result == 0) {
        std::cout << "Successfully processed " << file_size << " bytes" << std::endl;
        
        auto total_time = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time).count();
        auto file_read_time = std::chrono::duration_cast<std::chrono::microseconds>(file_read_end - file_read_start).count();
        auto lcg_time = std::chrono::duration_cast<std::chrono::microseconds>(lcg_end - lcg_start).count();
        auto threading_time = std::chrono::duration_cast<std::chrono::microseconds>(threading_end - threading_start).count();
        auto file_write_time = std::chrono::duration_cast<std::chrono::microseconds>(file_write_end - file_write_start).count();
        
        std::cout << "\n=== Performance Statistics ===" << std::endl;
        std::cout << "Total time: " << total_time << " μs" << std::endl;
        std::cout << "File read: " << file_read_time << " μs (" 
                  << (100.0 * file_read_time / total_time) << "%)" << std::endl;
        std::cout << "LCG generation: " << lcg_time << " μs (" 
                  << (100.0 * lcg_time / total_time) << "%)" << std::endl;
        std::cout << "Multi-threading processing: " << threading_time << " μs (" 
                  << (100.0 * threading_time / total_time) << "%)" << std::endl;
        std::cout << "File write: " << file_write_time << " μs (" 
                  << (100.0 * file_write_time / total_time) << "%)" << std::endl;
        auto theoretical_work_time = static_cast<long long>(file_size / 1000); // примерное время обработки данных
        auto threading_overhead = (threading_time > theoretical_work_time) ? (threading_time - theoretical_work_time) : 0;
        std::cout << "Threading overhead (estimated): " << threading_overhead << " μs" << std::endl;
        std::cout << "Throughput: " << (file_size * 1000000.0 / total_time / 1024 / 1024) << " MB/s" << std::endl;
        
        return 0;
    } else {
        std::cerr << "Error writing output file" << std::endl;
        return 1;
    }
}
