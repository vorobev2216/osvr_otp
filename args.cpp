#include "otp.h"
#include <unistd.h>
#include <iostream>
#include <cstdlib>

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " -i <input_file> -o <output_file> "
              << "-x <seed> -a <multiplier> -c <increment> -m <modulus>" << std::endl;
    std::cout << "Example: " << program_name << " -i /path/to/text.txt -o /path/to/cipher.txt "
              << "-x 4212 -a 84589 -c 45989 -m 217728" << std::endl;
}

int parse_args(int argc, char* argv[], ProgramArgs& args) {
    int opt;
    bool has_input = false, has_output = false;
    bool has_x = false, has_a = false, has_c = false, has_m = false;
    
    args.lcg_params.x = 0;
    args.lcg_params.a = 0;
    args.lcg_params.c = 0;
    args.lcg_params.m = 0;
    
    while ((opt = getopt(argc, argv, "i:o:x:a:c:m:h")) != -1) {
        switch (opt) {
            case 'i':
                args.input_file = optarg;
                has_input = true;
                break;
            case 'o':
                args.output_file = optarg;
                has_output = true;
                break;
            case 'x':
                args.lcg_params.x = std::stoull(optarg);
                has_x = true;
                break;
            case 'a':
                args.lcg_params.a = std::stoull(optarg);
                has_a = true;
                break;
            case 'c':
                args.lcg_params.c = std::stoull(optarg);
                has_c = true;
                break;
            case 'm':
                args.lcg_params.m = std::stoull(optarg);
                has_m = true;
                break;
            case 'h':
                print_usage(argv[0]);
                return 1;
            default:
                std::cerr << "хз что ввели" << std::endl;
                print_usage(argv[0]);
                return -1;
        }
    }
    
    
    if (!has_input || !has_output || !has_x || !has_a || !has_c || !has_m) {
        std::cerr << "нет всех параметров" << std::endl;
        print_usage(argv[0]);
        return -1;
    }
    

    if (args.lcg_params.m == 0) {
        std::cerr << "ошибка: модуль не может быть равен нулю" << std::endl;
        return -1;
    }
    
    return 0;
}
