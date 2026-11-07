CXX:=clang++
CXX_FLAGS:=-O2 -g -pipe -std=c++20 -Wall -march=x86-64 
CXX_FLAGS_NATIVE:=-O3 -pipe -std=c++20 -Wall -march=native -mtune=native 
CXX_FLAGS_DEBUG:=-O0 -g3 -pipe -std=c++20 -Wall -Wextra -fno-omit-frame-pointer -fsanitize=address
CXX_FLAGS_TESTING:=-O2 -g -pipe -flto=thin -std=c++20 -Wall -march=x86-64 -g -Wextra -fsanitize=undefined,address -g
CXX_OBJECTS := build/assembly.o build/vm.o build/main.o 


CLANG := $(shell which clang 2>/dev/null)
ifeq ($(CLANG),)
$(error "ERROR - Clang is not found on that pc, please install clang")
endif

.PHONY: all linker debug native install clean main testing


all: main

linker:
	$(CXX) -O2 -g1 -march=x86-64 -pipe -std=c++20 -Wall src/linker/linker.cpp -o ld.archm64

as:
	$(CXX) -O2 -g1 -march=x86-64 -pipe -std=c++20 -Wall src/assembly/main.cpp src/assembly/assembly.cpp -o as.archm64

main: $(CXX_OBJECTS)
	$(CXX) $(CXX_FLAGS) $(CXX_OBJECTS) -o archm64

vpath %.cpp src src/assembly 
      
native: CXX_FLAGS=$(CXX_FLAGS_NATIVE)
native: $(CXX_OBJECTS)
	@echo "WARNING - -march=native makes executable only work with your cpu"
	@echo "INFO - if you want more optimized executable, use make faster"
	$(CXX) $(CXX_FLAGS_NATIVE) $(CXX_OBJECTS) -o archm64

debug: CXX_FLAGS=$(CXX_FLAGS_DEBUG)
debug: $(CXX_OBJECTS)
	$(CXX) $(CXX_FLAGS_DEBUG) $(CXX_OBJECTS) -o archm64

testing: CXX_FLAGS=$(CXX_FLAGS_TESTING)
testing: $(CXX_OBJECTS)
	$(CXX) $(CXX_FLAGS_TESTING) $(CXX_OBJECTS) -o archm64

build/%.o: %.cpp
	@mkdir -p build
	$(CXX) $(CXX_FLAGS) -c $< -o $@  

install:
	mkdir -p ~/.local/bin/include_archm64/
	cp vm_include/entry0.asm ~/.local/bin/include_archm64/entry0.asm
	cp archm64 /usr/bin/archm64
	cp as.archm64 /usr/bin/as.archm64
	cp ld.archm64 /usr/bin/ld.archm64

clean:
	rm -f ./archm64 ./as.archm64 ./ld.archm64
	rm -f build/*.o
