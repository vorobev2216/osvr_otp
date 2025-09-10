#include "otp.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <iostream>
#include <cstdlib>
#include <cerrno>
#include <cstring>

int read_file_to_memory(const std::string& filename, uint8_t** data, size_t* size) {
    int fd = open(filename.c_str(), O_RDONLY);
    if (fd == -1) {
        std::cerr << "ошибка открытия входного файла " << filename << ": " 
                  << strerror(errno) << std::endl;
        return -1;
    }
    
    struct stat file_stat;
    if (fstat(fd, &file_stat) == -1) {
        std::cerr << "ошибка получения размера файла: " << strerror(errno) << std::endl;
        close(fd);
        return -1;
    }
    
    *size = file_stat.st_size;
    
    if (*size > MAX_FILE_SIZE) {
        std::cerr << "Error: File size (" << *size << " bytes) exceeds maximum allowed size ("
                  << MAX_FILE_SIZE << " bytes)" << std::endl;
        close(fd);
        return -1;
    }
    
    if (*size == 0) {
        std::cerr << "ошибка: входной файл пуст" << std::endl;
        close(fd);
        return -1;
    }
    
    *data = static_cast<uint8_t*>(mmap(nullptr, *size, PROT_READ, MAP_PRIVATE, fd, 0));
    if (*data == MAP_FAILED) {
        std::cerr << "ошибка отображения файла в память: " << strerror(errno) << std::endl;
        close(fd);
        return -1;
    }
    
    close(fd);
    return 0;
}

int write_memory_to_file(const std::string& filename, const uint8_t* data, size_t size) {
    int fd = open(filename.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1) {
        std::cerr << "ошибка создания выходного файла " << filename << ": " 
                  << strerror(errno) << std::endl;
        return -1;
    }
    
    ssize_t bytes_written = 0;
    ssize_t total_written = 0;
    
    while (total_written < static_cast<ssize_t>(size)) {
        bytes_written = write(fd, data + total_written, size - total_written);
        if (bytes_written == -1) {
            if (errno == EINTR) {
                continue; 
            }
            std::cerr << "ошибка записи в файл: " << strerror(errno) << std::endl;
            close(fd);
            return -1;
        }
        total_written += bytes_written;
    }
    
    close(fd);
    return 0;
}
