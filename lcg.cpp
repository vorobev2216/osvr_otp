#include "otp.h"
#include <cstring>

void* lcg_thread_func(void* arg) {
    LCGContext* ctx = static_cast<LCGContext*>(arg);
    
    uint64_t current = ctx->params.x;
    
    
    // X(n+1) = (a * X(n) + c) mod m
    for (size_t i = 0; i < ctx->buffer_size; i++) {
        current = (ctx->params.a * current + ctx->params.c) % ctx->params.m;
        
        ctx->output_buffer[i] = static_cast<uint8_t>(current & 0xFF);
    }
    
    return nullptr;
}
