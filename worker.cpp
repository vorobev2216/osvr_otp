#include "otp.h"
#include <iostream>

void* worker_thread_func(void* arg) {
    WorkerContext* ctx = static_cast<WorkerContext*>(arg);
    
    for (size_t i = 0; i < ctx->chunk_size; i++) {
        ctx->output_data[ctx->start_offset + i] = 
            ctx->input_data[ctx->start_offset + i] ^ ctx->key_data[ctx->start_offset + i];
    }
    
    // Ожидаем на барьере
    int barrier_result = pthread_barrier_wait(ctx->barrier);
    if (barrier_result != 0 && barrier_result != PTHREAD_BARRIER_SERIAL_THREAD) {
        std::cerr << "Worker " << ctx->worker_id << ": Barrier wait failed" << std::endl;
    }
    
    return nullptr;
}
