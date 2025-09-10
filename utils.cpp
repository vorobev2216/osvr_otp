#include "otp.h"
#include <unistd.h>
#include <iostream>

int get_cpu_count() {
    long cpu_count = sysconf(_SC_NPROCESSORS_ONLN);
    if (cpu_count == -1) {
        std::cerr << "ошибка получения количества ядер ЦП" << std::endl;
        return 1;
    }
    return static_cast<int>(cpu_count);
}
