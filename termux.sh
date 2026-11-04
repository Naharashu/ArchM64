echo "Building archm64..."
clang++ -O1 src/*.cpp src/assembly/*.cpp -o archm64 -pipe -std=c++20
echo "Building nwld..."
clang++ -O2 src/linker/linker.cpp -o nwld -pipe -std=c++20
echo "Done."
