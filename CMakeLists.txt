cmake_minimum_required(VERSION 3.10) # Lowered for better compatibility
project(SwaCompiler)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT APPLE)
    set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
endif()

find_package(LLVM REQUIRED CONFIG
    HINTS /usr/lib/llvm-21/lib/cmake/llvm /usr/lib/llvm21/lib/cmake/llvm)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")
if(LLVM_PACKAGE_VERSION VERSION_LESS "21.0.0")
    message(FATAL_ERROR "Found LLVM ${LLVM_PACKAGE_VERSION}, but version 21.0.0+ is required.")
endif()

include_directories(${LLVM_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

# find_program(CLANG_TIDY_EXE NAMES "clang-tidy")
# if(CLANG_TIDY_EXE)
#     set(CMAKE_CXX_CLANG_TIDY ${CLANG_TIDY_EXE})
# endif()

include_directories(include)

add_executable(swa
    src/lexer.cpp
    src/exception.cpp
    src/errors/error.cpp
    src/errors/messages.cpp
    src/parser.cpp
    src/ast/symboltable.cpp
    src/declaration_visitor.cpp
    src/codegen_visitor.cpp
    src/compiler/typechecker.cpp
    src/compiler.cpp
    src/debug_info.cpp
    src/modules.cpp
    src/cli.cpp
    src/swa.cpp
)

llvm_map_components_to_libnames(llvm_libs
    core
    support
    native
)

target_link_libraries(swa LLVM)
find_package(GTest REQUIRED)

add_executable(compiler_tests
  src/ast/symboltable.cpp
  src/lexer.cpp
  src/parser.cpp
  src/exception.cpp
  src/errors/error.cpp
  src/errors/messages.cpp
  src/declaration_visitor.cpp
  src/codegen_visitor.cpp
  src/compiler.cpp
  src/debug_info.cpp
  src/modules.cpp
  src/compiler/typechecker.cpp
  src/cli.cpp

  tests/lexer_tests.cpp
  tests/parser_tests.cpp
  tests/compiler_tests.cpp
  tests/regression_tests.cpp
  tests/main.cpp
)
target_link_libraries(compiler_tests
    GTest::gtest
    GTest::gtest_main
    pthread
    LLVM
)
target_compile_definitions(compiler_tests PRIVATE
    SWA_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

install(TARGETS swa DESTINATION bin)
install(DIRECTORY std/ DESTINATION share/swa/std)
set(CPACK_PACKAGE_NAME "swa")
set(CPACK_PACKAGE_VENDOR "Engagements")
set(CPACK_PACKAGE_VERSION "0.0.1")
set(CPACK_PACKAGE_CONTACT "pathe.sene@gmail.com")
set(CPACK_PACKAGE_DESCRIPTION "A multi dialect compiler")

set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "llvm (>= 21.0.0)")

install(TARGETS swa DESTINATION bin)
if(APPLE)
    set(CPACK_GENERATOR "DragNDrop") # Creates a .dmg
    # Install the libLLVM.dylib into the Frameworks folder of the bundle
    install(FILES "${LLVM_LIBRARY_DIR}/libLLVM.dylib" DESTINATION Frameworks)

    # Set the RPATH so the binary looks in the right place
    set_target_properties(swa PROPERTIES INSTALL_RPATH "@executable_path/../Frameworks")
elseif(UNIX)
  set(CPACK_GENERATOR "TGZ;DEB;RPM")  # Creates .tar.gz and .deb
endif()

include(CPack)
