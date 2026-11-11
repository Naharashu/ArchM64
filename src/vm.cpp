#include "vm.h"
#include "error_codes.h"
#include <bit>
#include <cmath>
#include <cstdint>
#include <thread>
#include <utility>

double add_double(double a, double b) {
    return a + b;
}

double subtract_double(double a, double b) {
    return a - b;
}

double multiply_double(double a, double b) {
    return a * b;
}

double divide_double(double a, double b) {
    return a / b;
}

extern "C" void print(uint64_t reg) {
    printf("%c", (char)reg);
    fflush(stdout);
}

extern "C" uint64_t input() {
    int value = std::cin.get();
    return value == -1 ? 0 : static_cast<uint8_t>(value);
}




int archm64::interpret(const uint32_t &ip) {
    uint8_t i = 0;
    this->pc = ip;
    while (pc < prog_size) {
        try {
            i = fetch8();
            switch (i) {
                case NOOP:
                    continue;
                    break;
                case MV: {
                    uint8_t r = fetch8();
                    uint64_t val = fetch64(pc);

                    this->reg[r] = val;
                    break;
                }
                case ADD: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    this->reg[r] = (this->reg[r] + this->reg[r2]);
                    __int128_t res = (this->reg[r] + this->reg[r2]);
                    if (res > UINT64_MAX)
                        cf = true;
                    break;
                }
                case SUB: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    this->reg[r] = (this->reg[r] - this->reg[r2]);
                    __int128_t res = (this->reg[r] - this->reg[r2]);
                    if (res < 0)
                        cf = true;
                    break;
                }
                case NEG: {
                    uint8_t r = fetch8();
                    this->reg[r] = 0 - this->reg[r];
                    break;
                }
                case INC: {
                    uint8_t r = fetch8();
                    this->reg[r]++;
                    break;
                }
                case DEC: {
                    uint8_t r = fetch8();
                    this->reg[r]--;
                    break;
                }
                case MUL: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();

                    this->reg[r] = (this->reg[r] * this->reg[r2]);
                    break;
                }
                case DIV: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    if (this->reg[r2] == 0) {
                        exception_push(DZ);
                        if (warning_rt) {
                            std::cerr << "[Warning]: division by zero is undefined, value of r" << r << " set to 0\n";
                        }
                        break;
                    }
                    this->reg[r] = (this->reg[r] / this->reg[r2]);
                    break;
                }
                case IMUL: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    this->reg[r] = (uint64_t)((int64_t)this->reg[r] * (int64_t)this->reg[r2]);
                    break;
                }
                case IDIV: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    if (this->reg[r2] == 0) {
                        exception_push(DZ);
                        if (warning_rt) {
                            std::cerr << "[Warning]: division by zero is undefined, value of r" << r << " set to 0\n";
                        }
                        break;
                    }
                    this->reg[r] = (uint64_t)((int64_t)this->reg[r] / (int64_t)this->reg[r2]);
                    break;
                }
                case XOR_: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    this->reg[r] ^= this->reg[r2];
                    break;
                }
                case AND_: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    this->reg[r] &= this->reg[r2];
                    break;
                }
                case OR_: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    this->reg[r] |= this->reg[r2];
                    break;
                }
                case SHL: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    this->reg[r] <<= this->reg[r2];
                    break;
                }
                case SHR: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    this->reg[r] >>= this->reg[r2];
                    break;
                }
                case JMP: {
                    uint64_t addr = fetch64(pc);

                    if (addr < prog_size) {
                        pc = addr;
                        if (verbose)
                            std::cout << "[Info]: jumped to address " << addr << '\n';
                    }
                    break;
                }
                case CMP: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    uint64_t a = this->reg[r];
                    uint64_t b = this->reg[r2];
                    zf = a == b;
                    less = a < b;
                    bigger = a > b;
                    __int128_t res = (this->reg[r] - this->reg[r2]);
                    if (res < 0)
                        cf = true;
                    break;
                }
                case JZ: {
                    uint64_t addr = fetch64(pc);

                    if (addr < prog_size && zf) {
                        pc = addr;
                        if (verbose)
                            std::cout << "[Info]: jumped if zero flag to address " << addr << '\n';
                    }
                    break;
                }
                case JNZ: {
                    uint64_t addr = fetch64(pc);

                    if (addr < prog_size && !zf) {
                        pc = addr;
                        if (verbose)
                            std::cout << "[Info]: jumped if not zero flag to address " << addr << '\n';
                    }
                    break;
                }
                case JC: {
                    uint64_t addr = fetch64(pc);

                    if (addr < prog_size && cf) {
                        pc = addr;
                        if (verbose)
                            std::cout << "[Info]: jumped if carry to address " << addr << '\n';
                    }
                    break;
                }
                case JNC: {
                    uint64_t addr = fetch64(pc);

                    if (addr < prog_size && !cf) {
                        pc = addr;
                        if (verbose)
                            std::cout << "[Info]: jumped if not carry to address " << addr << '\n';
                    }
                    break;
                }
                case STORE: {
                    uint8_t r = fetch8();

                    uint64_t addr = fetch64(pc);

                    wr8(addr, static_cast<uint8_t>(this->reg[r]));
                    break;
                }
                case LDM: {
                    uint8_t r = fetch8();
                    uint64_t addr = fetch64(pc);

                    this->reg[r] = rd8(addr);
                    break;
                }
                case JL: {
                    uint64_t addr = fetch64(pc);

                    if (addr < prog_size && less) {
                        pc = addr;
                        if (verbose)
                            std::cout << "[Info]: jumped if less to address " << addr << '\n';
                    }
                    break;
                }
                case JLE: {
                    uint64_t addr = fetch64(pc);

                    if (addr < prog_size && less && zf) {
                        pc = addr;
                        if (verbose)
                            std::cout << "[Info]: jumped if less and zero flag to address " << addr << '\n';
                    }
                    break;
                }
                case JB: {
                    uint64_t addr = fetch64(pc);

                    if (addr < prog_size && bigger) {
                        pc = addr;
                        if (verbose)
                            std::cout << "[Info]: jumped if bigger to address " << addr << '\n';
                    }
                    break;
                }
                case JBE: {
                    uint64_t addr = fetch64(pc);

                    if (addr < prog_size && bigger && zf) {
                        pc = addr;
                        if (verbose)
                            std::cout << "[Info]: jumped if bigger and zero flag to address " << addr << '\n';
                    }
                    break;
                }
                case JMPR: {
                    uint8_t r = fetch8();
                    uint64_t addr = this->reg[r];

                    if (addr < prog_size && zf) {
                        pc = addr;
                        if (verbose)
                            std::cout << "[Info]: jumped to address " << addr << " from r" << r << '\n';
                    }
                    break;
                }
                case PUSH: {
                    uint8_t r = fetch8();
                    if (sp < STACK_BASE + 7) {
                        return STACK_OVERFLOW;
                    }
                    push64(sp, reg[r]);
                    break;
                }
                case POP: {
                    uint8_t r = fetch8();
                    if (sp == MEM_SIZE - 1) {
                        return STACK_UNDERFLOW;
                    }
                    reg[r] = pop64(sp);
                    break;
                }
                case CALL: {
                    uint64_t addr = fetch64(pc);

                    if (addr < prog_size) {
                        if (sp < STACK_BASE + 7) {
                            return CALL_STACK_OVERFLOW;
                        }
                        push64(sp, pc);
                        pc = addr;
                        if (verbose)
                            std::cout << "[Info]: calling address " << addr << '\n';
                    } else {
                        std::cerr << "[Error]: calling out-of-bounds, called address " << addr << '\n';
                        return OUT_OF_BOUND_JUMP;
                    }
                    break;
                }
                case RET: {
                    if (sp == MEM_SIZE - 1) {
                        std::cerr << "[Error]: no return address found in call stack, ret called at address " << pc << '\n';
                        return NO_RETURN_ADDRESS;
                    } else {
                        uint64_t before = pc;
                        pc = pop64(sp);
                        if (verbose)
                            std::cout << "[Info]: returning to address " << pc << " from " << before << '\n';
                    }
                    break;
                }
                case BCALL: {
                    if(user_mode) {
                        epc = pc;
                        pc = exceptions[PE];
                        break;
                    }
                    uint8_t n = fetch8();
                    switch(n) {
                        case 0: {
                            this->reg[0] = 0xF01; // BIOS version
                            break;
                        }
                        case 1: {
                            std::exit(42);
                        }
                        case 2: {
                            return 0; // shutdown
                        }
                        case 3: {
                            std::this_thread::sleep_for(std::chrono::milliseconds(this->reg[0])); // sleep
                            break;
                        }
                        case 4: {
                            const auto now = std::chrono::system_clock::now();

                            const auto duration = now.time_since_epoch();
                            
                            auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration).count();

                            this->reg[0] = seconds; // rtc
                            break;
                        }
                        case 5: {
                            // disk_read 
                            // r31 disk_no
                            // r30 lba
                            // r29(lo 32bits) n
                            // r28 starting address 
                            // r0 output (0 - success, 1 - error)
                            int res = disk_pool[this->reg[31]%disk_count].read(reg[30], reg[29], static_cast<void*>(memory.data()+reg[28]));
                            reg[0] = res;
                            break;
                        }
                        case 6: {
                            // disk_write
                            // r31 disk_no
                            // r30 lba
                            // r29(lo 32 bits) n
                            // r28 starting address
                            // r0 output (0 - success, 1 - error)
                            int res = disk_pool[this->reg[31]%disk_count].write(reg[30], reg[29], static_cast<void*>(memory.data()+reg[28]));
                            reg[0] = res;
                            break;
                        }
                        case 7: {
                            // disk_flush
                            // r31 disk_no
                            disk_pool[this->reg[31]%disk_count].flush();
                            break;
                        }
                        case 8: {
                            // disk_count
                            // r0 output
                            reg[0] = disk_count;
                            break;
                        }
                        case 9: {
                            // Enable or disable paging
                            reg[32] = (uint8_t)!mmu; // 1 or 0 for paging mode
                            mmu = !mmu;
                            break;
                        }
                        case 10: {
                            // Enter user mode
                            user_mode = true;
                            break;
                        }
                    }
                    break;
                }
                case FADD: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    double left = std::bit_cast<double>(this->reg[r]);
                    double right = std::bit_cast<double>(this->reg[r2]);
                    this->reg[r] = std::bit_cast<uint64_t>(add_double(left, right));
                    break;
                }
                case FSUB: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    double left = std::bit_cast<double>(this->reg[r]);
                    double right = std::bit_cast<double>(this->reg[r2]);
                    this->reg[r] = std::bit_cast<uint64_t>(subtract_double(left, right));
                    break;
                }
                case FMUL: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    double left = std::bit_cast<double>(this->reg[r]);
                    double right = std::bit_cast<double>(this->reg[r2]);
                    this->reg[r] = std::bit_cast<uint64_t>(multiply_double(left, right));
                    break;
                }
                case FDIV: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    double left = std::bit_cast<double>(this->reg[r]);
                    double right = std::bit_cast<double>(this->reg[r2]);
                    //if(right==0)
                    this->reg[r] = std::bit_cast<uint64_t>(divide_double(left, right));
                    break;
                }
                case COPY: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    this->reg[r2] = this->reg[r];
                    break;
                }
                case SWAP: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    uint64_t temp = this->reg[r2];
                    this->reg[r2] = this->reg[r];
                    this->reg[r] = temp;
                    break;
                }
                case FMA: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    uint8_t r3 = fetch8();

                    double multiplicand = std::bit_cast<double>(this->reg[r]);
                    double multiplier = std::bit_cast<double>(this->reg[r2]);
                    double addend = std::bit_cast<double>(this->reg[r3]);
                    this->reg[r] = std::bit_cast<uint64_t>(std::fma(multiplicand, multiplier, addend));
                    break;
                }
                case LTF: {
                    uint8_t r = fetch8();
                    uint64_t val = fetch64(pc);

                    this->reg[r] = (double)val;
                    break;
                }
                case FTL: {
                    uint8_t r = fetch8();
                    this->reg[r] = std::round(this->reg[r]);
                    break;
                }
                case NOT: {
                    uint8_t r = fetch8();
                    this->reg[r] = ~this->reg[r];
                    break;
                }
                case ROR: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    this->reg[r] = std::rotr(this->reg[r], (uint8_t)this->reg[r2] & 63);
                    break;
                }
                case ROL: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    this->reg[r] = std::rotl(this->reg[r], (uint8_t)this->reg[r2] & 63);
                    break;
                }
                case ARX: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();
                    uint8_t r3 = fetch8();
                    uint8_t r4 = fetch8();
                    this->reg[r] = std::rotl((this->reg[r] + this->reg[r2]), (uint8_t)this->reg[r3] & 63) ^ this->reg[r4];
                    break;
                }
                case STORX: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();

                    if (r2 * 8 < MEM_SIZE) {
                        this->memory[(unsigned long)r2 * 8] = this->reg[r];
                    } else {
                        return OUT_OF_BOUND_MEMORY_ACCESS_WRITE;
                    }

                    break;
                }
                case LDMX: {
                    uint8_t r = fetch8();
                    uint8_t r2 = fetch8();

                    if (r2 * 8 < MEM_SIZE) {
                        this->reg[r] = this->memory[(unsigned long)r2 * 8];
                    } else {
                        return OUT_OF_BOUND_MEMORY_ACCESS_READ;
                    }
                    break;
                }
                case LDZERO: {
                    uint8_t r = fetch8();
                    this->reg[r] = 0;
                    break;
                }
                case RINB: {
                    uint8_t r = fetch8();
                    uint8_t port = fetch8();
                    switch(port) {
                        // STDIN
                        case 0: {
                            this->reg[r] = (uint8_t)input();
                            break;
                        }
                    }
                    break;
                }
                case WOUTB: {
                    uint8_t r = fetch8();
                    uint8_t port = fetch8();
                    switch(port) {
                        // STDOUT
                        case 0: {
                            print(this->reg[r]);
                            break;
                        }
                    }
                    break;
                }
                case EXTENSION: {
                    uint8_t n = fetch8();
                    [[likely]]
                    if(n==1) {
                        runExtension_DuoV(this->pc++);
                    }
                    break;
                }
                case SEVT: {
                    uint8_t r = fetch8();
                    const std::array<uint8_t, 7> exception_types = {DZ, ILI, PMW, PMR, PMX, SOF, PE};
                    const uint64_t table_addr = reg[r];
                    if (table_addr > prog_size || prog_size - table_addr < exception_types.size() * sizeof(uint64_t)) {
                        return OUT_OF_BOUND_MEMORY_ACCESS_READ;
                    }
                    for (uint64_t index = 0; index < exception_types.size(); index++) {
                        uint64_t entry_addr = table_addr + index * sizeof(uint64_t);
                        uint64_t handler = 0;
                        for (uint64_t byte = 0; byte < sizeof(uint64_t); byte++) {
                            handler |= static_cast<uint64_t>(memory[entry_addr + byte]) << (8 * byte);
                        }
                        exceptions[exception_types[index]] = handler;
                    }
                    break;
                }
                case ERET: {
                    exception_pop();
                    break;
                }
                case MV8: {
                    uint8_t r = fetch8();
                    uint8_t val = fetch8();

                    this->reg[r] = val;
                    break;
                }
                case MV16: {
                    uint8_t r = fetch8();
                    uint16_t val = fetch16(pc);

                    this->reg[r] = val;
                    break;
                }
                case MV32: {
                    uint8_t r = fetch8();
                    uint32_t val = fetch32(pc);

                    this->reg[r] = val;
                    break;
                }
                case LEA: {
                    uint8_t rd = FETCH, rb = FETCH, ri = FETCH, sc = fetch8();
                    uint64_t disp = fetch64(pc);
                    reg[rd] = reg[rb] + reg[ri] * sc + disp;
                    break;
                }
                case SETPTE: {
                    uint8_t ri = FETCH, rv = FETCH;
                    if (user_mode) { exception_push(PE); break; }
                    uint64_t page = reg[ri];
                    uint64_t pte = reg[rv];
                    if ((pte & PTE_P) && (pte >> 12) >= MEM_SIZE / PAGE_SIZE) throw Fault{page << 12, PF};
                    if (page >= MAX_PAGES) throw Fault{page, PF};
                    *pte_slot(page, true) = reg[rv];
                    break;
                }
                case HLT: {
                    return 0;
                }
                default: {
                    std::cerr << "[Error]: Unknown instruction '" << std::hex <<  (int)this->memory[pc] << "', stopping execution...\n";
                    exception_push(ILI);
                    break;
                }
                }
            } catch (const Fault& e) {
                exception_push(e.exc);
            }
    }
    return UNKNOWN_ERROR;
}


bool archm64::qual_bytecode(uint64_t start, uint64_t end, const uint8_t bytecode[]) {
    if (end >= prog_size)
        return false;
    return std::memcmp(this->memory.data() + start, bytecode, end - start) == 0;
}
void archm64::analyzer(std::vector<uint8_t> &prog) {
    uint64_t size = prog.size();
    for (uint64_t i = 0; i < size;) {
        if (prog[i] == MV && i + 23 < size && prog[i + 10] == MV &&
            (prog[i + 20] == ADD || prog[i + 20] == SUB || prog[i + 20] == MUL || prog[i + 20] == DIV ||
             prog[i + 20] == IMUL || prog[i + 20] == IDIV || prog[i + 20] == XOR_ || prog[i + 20] == AND_ ||
             prog[i + 20] == OR_)) {
            // mv r0, imm1(8)
            // mv r1, imm2(8)
            // add, r0, r1
            // ->
            // mv, r0, imm1+imm2
            // mv, r1, imm2
            // (constant folding)

            std::cout << "started constan folding\n";
            uint8_t a = prog[i + 1];
            uint8_t b = prog[i + 11];
            uint8_t c = prog[i + 21];
            uint8_t d = prog[i + 22];
            if (a != c || b != d) {
                i += 23;
                continue;
            }
            uint64_t temp_indx1 = i + 2;
            uint64_t temp_indx2 = i + 12;
            uint64_t val = into64(temp_indx1, prog);
            uint64_t val2 = into64(temp_indx2, prog);
            uint8_t opcode = prog[i + 20];
            uint64_t v = 0;
            switch (opcode) {
                case ADD:
                    v = val + val2;
                    break;
                case SUB:
                    v = val - val2;
                    break;
                case MUL:
                    v = val * val2;
                    break;
                case DIV:
                    v = val / val2;
                    break;
                case IMUL:
                    v = (int64_t)val * (int64_t)val2;
                    break;
                case IDIV:
                    v = (int64_t)val / (int64_t)val2;
                    break;
                case XOR_:
                    v = val ^ val2;
                    break;
                case AND_:
                    v = val & val2;
                    break;
                case OR_:
                    v = val | val2;
                    break;
                default:
                    break;
            }

            std::array<uint8_t, 8> newvalr0 = slice64(v);
            temp_indx1 = 0;
            for (uint64_t j = i + 2; j < i + 10; j++) {
                prog[j] = newvalr0[temp_indx1];
                temp_indx1++;
            }
            for (uint64_t k = i + 20; k < i + 23; k++)
                prog[k] = NOOP; // noop
            i += 23;
        } else if (i + 3 < size && prog[i] == PUSH && prog[i + 2] == POP) {
            if (prog[i + 1] == prog[i + 3]) {
                // push r0
                // pop r0
                // ->
                // NOOP (dead code)
                for (uint64_t k = i; k < i + 4; k++)
                    prog[k] = NOOP; // noop
            } else {
                // push r0
                // pop r1
                // ->
                // copy r0 r1 (faster and smaller code)
                prog[i] = COPY;
                prog[i + 2] = prog[i + 3];
                prog[i + 3] = NOOP;
            }
            i += 4;
        } else if (i + 2 < size && (prog[i] == COPY || prog[i] == SWAP) && prog[i + 1] == prog[i + 2]) {
            // copy r0 r0
            // swap r0 r0
            // ->
            // nop (dead code)
            prog[i] = NOOP;
            prog[i + 1] = NOOP;
            prog[i + 2] = NOOP;
            i += 3;
        } else
            i++;
    }
}

bool archm64::load_program(const std::vector<uint8_t> &prog) {
    if (prog.size() > memory.size())
        return false;

    std::memcpy(memory.data(), prog.data(), prog.size());
    prog_size = prog.size();
    return true;
}
void archm64::register_dump() {
    std::cout << "archm64 register dump(Zero-value registers not printed):\n";
    for (uint16_t i = 0; i < 32; i++) {
        auto val = this->reg[i];
        if (val != 0) {
            std::cout << "R" << i << " = " << std::dec << val << std::dec << ' ';
            if (i != 0 && (i % 8) == 0)
                std::cout << '\n';
        }
    }
    std::cout << '\n';
    return;
}

void archm64::runExtension_DuoV(const uint32_t& ip) {
    const uint8_t opcode = memory[ip];
    switch(opcode) {
        case VMVQW: {
            uint8_t r = fetch8();
            int64_t value = static_cast<int64_t>(fetch64(pc));
            vreg[r].as_i64[0] = value;
            return;
        } 
        case VMVDW: {
            uint8_t r = fetch8();
            int32_t value = static_cast<int32_t>(fetch32(pc));
            vreg[r].as_i32[0] = value;
            return;
        }
        case VMVW: {
            uint8_t r = fetch8();
            int16_t value = static_cast<int16_t>(fetch16(pc));
            vreg[r].as_i16[0] = value;
            return;
        }
        case VMV: {
            uint8_t r = fetch8();
            vreg[r].as_u8[0] = fetch8();
            return;
        }
        case VMVSP: {
            uint8_t r = fetch8();
            float value = std::bit_cast<float>(fetch32(pc));
            vreg[r].as_f32[0] = value;
            return;
        }
        case VMVDP: {
            uint8_t r = fetch8();
            double value = std::bit_cast<double>(fetch64(pc));
            vreg[r].as_f64[0] = value;
            return;
        }
        case VMVLQW: {
            uint8_t r = fetch8();
            int64_t value = static_cast<int64_t>(fetch64(pc));
            uint8_t n = FETCH % 2;
            vreg[r].as_i64[n] = value;
            return;
        }
        case VADDQW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i64[0] += vreg[rsrc].as_i64[0];
            vreg[rdst].as_i64[1] += vreg[rsrc].as_i64[1];
            return;
        }
        case VSUBQW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i64[0] -= vreg[rsrc].as_i64[0];
            vreg[rdst].as_i64[1] -= vreg[rsrc].as_i64[1];
            return;
        }
        case VMULQW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i64[0] *= vreg[rsrc].as_i64[0];
            vreg[rdst].as_i64[1] *= vreg[rsrc].as_i64[1];
            return;
        }
        case VDIVQW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i64[0] /= vreg[rsrc].as_i64[0];
            vreg[rdst].as_i64[1] /= vreg[rsrc].as_i64[1];
            return;
        }
        case VADDDW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i32[0] += vreg[rsrc].as_i32[0];
            vreg[rdst].as_i32[1] += vreg[rsrc].as_i32[1];
            return;
        }
        case VSUBDW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i32[0] -= vreg[rsrc].as_i32[0];
            vreg[rdst].as_i32[1] -= vreg[rsrc].as_i32[1];
            return;
        }
        case VMULDW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i32[0] *= vreg[rsrc].as_i32[0];
            vreg[rdst].as_i32[1] *= vreg[rsrc].as_i32[1];
            return;
        }
        case VDIVDW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i32[0] /= vreg[rsrc].as_i32[0];
            vreg[rdst].as_i32[1] /= vreg[rsrc].as_i32[1];
            return;
        }
        case VADDW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i16[0] += vreg[rsrc].as_i16[0];
            vreg[rdst].as_i16[1] += vreg[rsrc].as_i16[1];
            return;
        }
        case VSUBW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i16[0] -= vreg[rsrc].as_i16[0];
            vreg[rdst].as_i16[1] -= vreg[rsrc].as_i16[1];
            return;
        }
        case VMULW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i16[0] *= vreg[rsrc].as_i16[0];
            vreg[rdst].as_i16[1] *= vreg[rsrc].as_i16[1];
            return;
        }
        case VDIVW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i16[0] /= vreg[rsrc].as_i16[0];
            vreg[rdst].as_i16[1] /= vreg[rsrc].as_i16[1];
            return;
        }
        case VADD: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_u8[0] += vreg[rsrc].as_u8[0];
            vreg[rdst].as_u8[1] += vreg[rsrc].as_u8[1];
            return;
        }
        case VSUB: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_u8[0] -= vreg[rsrc].as_u8[0];
            vreg[rdst].as_u8[1] -= vreg[rsrc].as_u8[1];
            return;
        }
        case VMUL: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_u8[0] *= vreg[rsrc].as_u8[0];
            vreg[rdst].as_u8[1] *= vreg[rsrc].as_u8[1];
            return;
        }
        case VDIV: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_u8[0] /= vreg[rsrc].as_u8[0];
            vreg[rdst].as_u8[1] /= vreg[rsrc].as_u8[1];
            return;
        }
        case VADDSP: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_f32[0] += vreg[rsrc].as_f32[0];
            vreg[rdst].as_f32[1] += vreg[rsrc].as_f32[1];
            return;
        }
        case VSUBSP: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_f32[0] -= vreg[rsrc].as_f32[0];
            vreg[rdst].as_f32[1] -= vreg[rsrc].as_f32[1];
            return;
        }
        case VMULSP: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_f32[0] *= vreg[rsrc].as_f32[0];
            vreg[rdst].as_f32[1] *= vreg[rsrc].as_f32[1];
            return;
        }
        case VDIVSP: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i32[0] /= vreg[rsrc].as_i32[0];
            vreg[rdst].as_i32[1] /= vreg[rsrc].as_i32[1];
            return;
        }
        case VADDDP: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_f64[0] += vreg[rsrc].as_f64[0];
            vreg[rdst].as_f64[1] += vreg[rsrc].as_f64[1];
            return;
        }
        case VSUBDP: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_f64[0] -= vreg[rsrc].as_f64[0];
            vreg[rdst].as_f64[1] -= vreg[rsrc].as_f64[1];
            return;
        }
        case VMULDP: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_f64[0] *= vreg[rsrc].as_f64[0];
            vreg[rdst].as_f64[1] *= vreg[rsrc].as_f64[1];
            return;
        }
        case VDIVDP: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_f64[0] /= vreg[rsrc].as_f64[0];
            vreg[rdst].as_f64[1] /= vreg[rsrc].as_f64[1];
            return;
        }
        case VSTREGQW: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            uint8_t line = fetch8();
            reg[rdst] = vreg[rsrc].as_i64[line];
            return;
        }
        case VCMP: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            zf = vreg[rdst] == vreg[rsrc];
            bigger = vreg[rdst] > vreg[rsrc];
            less = vreg[rdst] < vreg[rsrc];
            return;
        }
        case VSHLQW: {
            uint8_t rdst = fetch8();
            uint8_t shift = fetch8();
            vreg[rdst].as_i64[0] <<= shift;
            vreg[rdst].as_i64[1] <<= shift;
            return;
        }
        case VSHRQW: {
            uint8_t rdst = fetch8();
            uint8_t shift = fetch8();
            vreg[rdst].as_i64[0] >>= shift;
            vreg[rdst].as_i64[1] >>= shift;
            return;
        }
        case VXOR: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            if(rdst == rsrc) {
                vreg[rdst].as_i64[0] = 0;
                vreg[rdst].as_i64[1] = 0;
                return;
            }
            vreg[rdst].as_i64[0] ^= vreg[rsrc].as_i64[0];
            vreg[rdst].as_i64[1] ^= vreg[rsrc].as_i64[1];
            return;
        }
        case VAND: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i64[0] &= vreg[rsrc].as_i64[0];
            vreg[rdst].as_i64[1] &= vreg[rsrc].as_i64[1];
            return;
        }
        case VOR: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i64[0] |= vreg[rsrc].as_i64[0];
            vreg[rdst].as_i64[1] |= vreg[rsrc].as_i64[1];
            return;
        }
        case VNOT: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i64[0] = ~vreg[rsrc].as_i64[0];
            vreg[rdst].as_i64[1] = ~vreg[rsrc].as_i64[1];
            return;
        }
        case VCOPY: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            vreg[rdst].as_i64[0] = vreg[rsrc].as_i64[0];
            vreg[rdst].as_i64[1] = vreg[rsrc].as_i64[1];
            return;
        }
        case VSWAP: {
            uint8_t rdst = fetch8();
            uint8_t rsrc = fetch8();
            std::swap(vreg[rdst], vreg[rsrc]);
            return;
        }
    }
    __builtin_unreachable();
}