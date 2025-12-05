#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <emmintrin.h>
#include <error.h>
#include <istream>
#include <memory>
#include <ratio>
#include <string>
#include <sys/mman.h>
#include <err.h>
#include <chrono>
#include <thread>
#include <type_traits>
#include <iostream>
#include <immintrin.h>

#define PAGE_SIZE 4096


double pointer_chasing(uint64_t* arr, unsigned long array_size) {
    uint64_t offset = 0;
    long cycles = __rdtsc();
    long iters=0;
    while (offset < array_size) {
        offset = arr[offset];
        ++iters;
    }
    long cycles2 = __rdtsc();
    return ((double)(cycles2 - cycles))/iters;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "./main <stride_size> <array_size>\n");
        exit(EXIT_FAILURE);
    }
    unsigned int stride_size = 1 << std::stoi(argv[1]);
    unsigned long array_size_bytes = 1 << std::stoul(argv[2]);
    array_size_bytes = PAGE_SIZE*((array_size_bytes + PAGE_SIZE - 1)/PAGE_SIZE);

    uint64_t* arr = (uint64_t*)mmap(NULL, array_size_bytes, 
            PROT_WRITE | PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (arr == MAP_FAILED) {
        err(EXIT_FAILURE, "failed to mmap");
    }

    unsigned long array_size = array_size_bytes/8;
    // prefaults array.
    memset(arr, 0, array_size_bytes);
    for (long i = 0; i < array_size; ++i) {
        arr[i] = i+stride_size;
    }

    long t = pointer_chasing(arr, array_size);
    printf("%ld\n", t);

    munmap(arr, array_size);

    return 0;
}

// not currently using this code.
#ifdef __x86_64__

uint64_t get_load_time_cycles(char* ptr) {
    uint32_t cycles;
    asm volatile(
        // temporarily included this line to get an idea of how long a cache miss is
        // "clflush (%1)". 
        "rdtscp             \n"
        "lfence             \n"
        "mov %%eax, %%esi   \n"
        "mov (%1), %%r8     \n"
        "rdtscp             \n"
        "sub %%esi, %%eax   \n"
        : "=a"(cycles) : "D"(ptr) :
        "rsi", "r8", "rcx", "rdx", "memory"
    );
    return (uint64_t)cycles;
}

#endif

