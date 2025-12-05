#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <error.h>
#include <istream>
#include <memory>
#include <ratio>
#include <string>
#include <sys/mman.h>
#include <err.h>
#include <chrono>
#include <type_traits>
#include <iostream>

#define PAGE_SIZE 4096

#ifdef __x86_64__
uint64_t get_load_time_cycles(char* ptr) {
    uint32_t cycles;
    asm volatile(
        "rdtscp             \n"
        "mov %%eax, %%esi   \n"
        "mov (%1), %%r8     \n"
        "rdtscp             \n"
        "sub %%esi, %%eax   \n"
        : "=a"(cycles) : "d"(ptr) :
    );
    return (uint64_t)cycles;
}

#endif


uint64_t get_load_time(char* ptr) {
    static_assert(std::is_same_v<std::chrono::high_resolution_clock::period,std::nano>);
    auto init_time = std::chrono::high_resolution_clock::now();
    *(volatile char*)ptr;
    auto final_time = std::chrono::high_resolution_clock::now();
    std::chrono::high_resolution_clock::duration diff = final_time - init_time;
    return (uint64_t)diff.count();
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "./main <stride_size> <array_size>\n");
        exit(EXIT_FAILURE);
    }
    int stride_size = std::stoi(argv[1]);
    int array_size = std::stoi(argv[2]);

    array_size = PAGE_SIZE*((array_size + PAGE_SIZE - 1)/PAGE_SIZE);


    char* arr = (char*)mmap(NULL, array_size, 
            PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (arr == MAP_FAILED) {
        err(EXIT_FAILURE, "failed to mmap");
    }

    // prefaults array.
    memset(arr, 0, array_size);

    std::unique_ptr<uint64_t[]> results(new uint64_t[array_size / stride_size]);
    int off = 0;

    for (int i = 0; i < array_size; i += stride_size) {
        #ifdef USE_TSC
        uint64_t t = get_load_time_cycles(arr + i);
        #else
        uint64_t t = get_load_time(arr + i);
        #endif
        results[off++] = t;
    }

    for (int i = 0; i < array_size / stride_size; ++i) {
        std::cout << results[i] << std::endl;
    }

    munmap(arr, array_size);

    return 0;
}

