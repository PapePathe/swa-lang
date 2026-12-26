# /usr/bin/bash

set -euxo pipefail

if [[ $# -eq 0 ]]; then
    echo "Error: No arguments provided."
    echo "Usage: $0 [argument]"
    exit 1
fi

 LLVM_INSTALL_DIR=/usr/include/llvm/

 CC=$(command -v clang-21 || command -v clang)
 CXX=$(command -v clang++-21 || command -v clang++)

 cmake -DLLVM_INSTALL_DIR=$LLVM_INSTALL_DIR \
       -DCMAKE_C_COMPILER=$CC \
       -DCMAKE_CXX_COMPILER=$CXX \
       -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
       -G Ninja -B build .

 cd build

if [[ "$1" == "test" ]]; then
 cmake --build . --target compiler_tests
 ./compiler_tests
elif [[ "$1" == "swa" ]]; then
 cmake --build . --target swa
./swa run ../examples/hello.swa
./swa build ../examples/hello.swa
./swa test ../examples/hello.swa
fi
