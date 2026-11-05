#ifndef NANOVM_H
#define NANOVM_H

#include <algorithm>
#include <bit>
#include <cstdint>
#include <array>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <unordered_map>
#include <vector>
#include "error_codes.h"
#include "disk_driver/disk.h"

#define MEM_SIZE (1024 * 1024 * 32)
#define STACK_SIZE (1024 * 1024)
#define CALL_STACK_SIZE (512 * 512)
#define FETCH (this->memory[this->pc++])

#include "common.h"


#include <cstdint>
#include <cstring>
#include <algorithm>

struct vecreg {
    union {
        float as_f32[4];
        double as_f64[2];
        int64_t as_i64[2];
        int32_t as_i32[4];
        int16_t as_i16[8];
        uint8_t as_u8[16];
    };

    bool operator==(const vecreg& other) const {
        return std::memcmp(as_u8, other.as_u8, 16) == 0;
    }

    auto operator<=>(const vecreg& other) const {
        return std::lexicographical_compare_three_way(
            as_u8, as_u8 + 16,
            other.as_u8, other.as_u8 + 16
        );
    }
};



class archm64 {
    public:
    typedef int (*Func)(void* regs, void* mem, void* stack, void* callstack);

    

    std::array<uint8_t, MEM_SIZE> memory;
    std::array<uint64_t, STACK_SIZE> stack;
    std::array<uint64_t, CALL_STACK_SIZE> callstack;

    uint64_t sp=0;
    uint64_t csp = 0;
    bool zf = false;
    bool less = false;
    bool bigger = false;
    bool cf = false;
    uint64_t reg[32];
    vecreg vreg[16];
    uint64_t pc=0;
    uint64_t prog_size = 0;
    bool verbose=false;
    bool opt=false;
    bool warning_rt=false;
    bool user_mode=false;

    disk disk_pool[8];
    int disk_count = 0;

    std::unordered_map<uint8_t, uint64_t> exceptions;


    archm64() {
        for(uint64_t &x : reg) x = 0; 
        for(uint8_t &y : memory) y = 0;
        exceptions[DZ] = 9;
        exceptions[ILI] = 9;
        exceptions[PMW] = 9;
        exceptions[PMR] = 9;
        exceptions[PMX] = 9;
        exceptions[SOF] = 9;
        exceptions[PE] = 9;
    }

    std::array<uint8_t, 8> slice64(uint64_t i) {
        std::array<uint8_t, 8> res;
        std::memcpy(res.data(), &i, sizeof(i));
        return res;
    }

    inline uint64_t fetch64(uint64_t &i) {
        uint64_t res = 0;
        for(int a=0;a<8;a++) {
            res |= (uint64_t)(this->memory[i++]) << (8*a);
        }
        return res;
    }

    inline uint32_t fetch32(uint64_t &i) {
        uint32_t res = 0;
        for(int a=0;a<4;a++) {
            res |= (uint64_t)(this->memory[i++]) << (8*a);
        }
        return res;
    }

    inline uint64_t fetch16(uint64_t &i) {
        uint16_t res = 0;
        for(int a=0;a<2;a++) {
            res |= (uint64_t)(this->memory[i++]) << (8*a);
        }
        return res;
    }

    inline uint64_t into64(uint64_t &i, std::vector<uint8_t> m) {
        uint64_t res = 0;
        for(int a=0;a<8;a++) {
            res |= (uint64_t)(m[i+a]) << (8*a);
        }
        return res;
    }

    inline void write64(uint64_t i, uint64_t n) {
        for(int a=0;a<8;a++) {
            this->memory[i++] = n << (8*a);
        }
    }


    int interpret(const uint32_t &ip);

    void runExtension_DuoV(const uint32_t &ip);

    bool qual_bytecode(uint64_t start, uint64_t end, const uint8_t bytecode[]);


    void analyzer(std::vector<uint8_t> &prog);

    bool load_program(const std::vector<uint8_t> &prog);

    void register_dump();



    ~archm64() {
        
    }
};

#endif