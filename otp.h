#ifndef OTP_H
#define OTP_H

#include <pthread.h>
#include <cstdint>
#include <string>
#include <vector>

#ifdef __APPLE__
struct pthread_barrier_t {
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    int count;
    int tripCount;
};

struct pthread_barrierattr_t {
    int dummy;
};

#define PTHREAD_BARRIER_SERIAL_THREAD (-1)

int pthread_barrier_init(pthread_barrier_t *barrier, const pthread_barrierattr_t *attr, unsigned int count);
int pthread_barrier_destroy(pthread_barrier_t *barrier);
int pthread_barrier_wait(pthread_barrier_t *barrier);
#endif

#define MAX_FILE_SIZE (100 * 1024 * 1024)

struct LCGParams {
    uint64_t x;  // начальное значение
    uint64_t a;  // множитель
    uint64_t c;  // приращение 
    uint64_t m;  // модуль
};

struct ProgramArgs {
    std::string input_file;
    std::string output_file;
    LCGParams lcg_params;
};

struct WorkerContext {
    pthread_barrier_t* barrier;
    const uint8_t* input_data;
    const uint8_t* key_data;
    uint8_t* output_data;
    size_t start_offset;
    size_t chunk_size;
    int worker_id;
};

struct LCGContext {
    LCGParams params;
    uint8_t* output_buffer;
    size_t buffer_size;
};

int parse_args(int argc, char* argv[], ProgramArgs& args);
int get_cpu_count();
void* lcg_thread_func(void* arg);
void* worker_thread_func(void* arg);
int read_file_to_memory(const std::string& filename, uint8_t** data, size_t* size);
int write_memory_to_file(const std::string& filename, const uint8_t* data, size_t size);
void print_usage(const char* program_name);

#endif
