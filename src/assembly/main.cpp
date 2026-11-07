#include <cstdint>
#include <cstring>
#include <fstream>
#include <sys/types.h>
#include <vector>
#include "./assembly.h"

int main(int argc, char** argv) {
    bool regdump = false;
    std::string filename = "";
    bool runit = false;
    bool runit_file = false;
    std::string filename_bytecode="";
    bool compiling = false;
    std::string output_file_name="out.bin";
    bool opt = false;
    bool entry0 = true;
    bool sym = false;
    if(argc<2) {
        std::cout << "Usage: as.archm64 [OPTIONS]\nType as.archm64 --help for more info\n";
        return 0;
    }
    if(strcmp(argv[1], "-v")==0) {
        std::cout << "Arch-M64 ASsembler 1.1\n";
        std::cout << "By Naharashu with love\n";
        return 0;
    }
    if(strcmp(argv[1], "--help")==0) {
        if(argc>2&&strcmp(argv[2], "march")==0) {
            std::cout << "march arguments: v1(default, Arch-M64 + DuoV), v2(indev, v1 + QuadV)\n";
            return 0;
        }
        std::cout << "as.archm64 [OPTIONS] <input file>:\n"
        << "-march= - sets architecture for Arch-M64, see more with 'help march'\n" 
        << "-v - version of as.archm64\n" 
        << "-o - sets name for output binary file\n"
        << "-opt - optimize bytecode\n"
        << "-fno-entry0 - not include entry0.asm\n"
        << "-fno-sym - doesnt generates .sym file\n";
        return 0;
    }
    for(int i=1;i<argc;i++) { 
        if(strcmp(argv[i], "-opt")==0) opt=true;
        else if(strcmp(argv[i], "-o")==0) {
            if(i+1<argc) output_file_name=argv[i+1];
            else {
                std::cerr << "[Error]: Output file name not specified(example: -o out.bin)\n";
                return 1;
            }
            i++;
        }

        else if(strcmp(argv[i], "-fno-entry0")==0) {
            entry0 = false;
        }
        else if(strcmp(argv[i], "-fno-sym")==0) {
            sym = true;
        }
        else if(!compiling&&argv[i][0]!='-') {
            filename=argv[i];
            compiling=true;
        }
        else {
            std::cerr << "[Error]: Passed unknown argument '" << argv[i] << "'\n";
            return 1;
        }
    }
    assembly as;
    as.opt=opt;
    as.no_sym=sym;
    as.use_entry0_as=entry0;
    try {
        if(compiling) as.init(filename);
    } catch(const assembly_error &e) {
        std::cerr << e.what();
        return 1;
    }
    std::vector<uint8_t> res;
    try {
        if(compiling) res = as.compile();
    } catch(const assembly_error &e) {
        std::cerr << e.what();
        return 1;
    }
    if(compiling) {     
        std::ofstream f(output_file_name, std::ios::out | std::ios::binary);
        f.write(reinterpret_cast<const char*>(res.data()), res.size()*sizeof(res[0]));
        f.close();
    }

    return 0;
}