cmake_minimum_required(VERSION 3.10) # Lowered for better compatibility
project(SwaCompiler VERSION 0.0.1)

option(BUILD_TESTING "Build the test suite (requires GoogleTest)" ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type of the compiler" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT APPLE)
    set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
endif()

find_package(LLVM REQUIRED CONFIG
    HINTS /usr/lib/llvm-21/lib/cmake/llvm
          /usr/lib/llvm21/lib/cmake/llvm
          /usr/lib64/llvm21/lib64/cmake/llvm)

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
add_definitions(-DSWA_VERSION="${PROJECT_VERSION}")

add_executable(swa
    src/lexer.cpp
    src/errors/error.cpp
    src/errors/messages.cpp
    src/parser.cpp
    src/ast/any.cpp
    src/ast/constant.cpp
    src/ast/map.cpp
    src/ast/symboltable.cpp
    src/ast/type.cpp
    src/declaration_visitor.cpp
    src/codegen_visitor.cpp
    src/compiler/flow_state.cpp
    src/compiler/type_lowering.cpp
    src/compiler/typechecker.cpp
    src/compiler/value_copy.cpp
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

if(BUILD_TESTING)
enable_testing()
find_package(GTest REQUIRED)

add_executable(compiler_tests
  src/ast/any.cpp
  src/ast/constant.cpp
  src/ast/map.cpp
  src/ast/symboltable.cpp
  src/ast/type.cpp
  src/lexer.cpp
  src/parser.cpp
  src/errors/error.cpp
  src/errors/messages.cpp
  src/declaration_visitor.cpp
  src/codegen_visitor.cpp
  src/compiler.cpp
  src/debug_info.cpp
  src/modules.cpp
  src/compiler/flow_state.cpp
  src/compiler/type_lowering.cpp
  src/compiler/typechecker.cpp
  src/compiler/value_copy.cpp
  src/cli.cpp

  tests/any_tests.cpp
  tests/array_tests.cpp
  tests/byte_tests.cpp
  tests/cli_tests.cpp
  tests/constant_tests.cpp
  tests/dep_tests.cpp
  tests/dialect_tests.cpp
  tests/error_value_tests.cpp
  tests/function_tests.cpp
  tests/global_tests.cpp
  tests/int64_tests.cpp
  tests/lexer_tests.cpp
  tests/list_tests.cpp
  tests/loop_tests.cpp
  tests/map_access_tests.cpp
  tests/map_tests.cpp
  tests/multiple_return_tests.cpp
  tests/parser_tests.cpp
  tests/pointer_tests.cpp
  tests/print_tests.cpp
  tests/regression_tests.cpp
  tests/std_errno_tests.cpp
  tests/std_files_tests.cpp
  tests/std_int64s_tests.cpp
  tests/std_json_tests.cpp
  tests/std_lists_tests.cpp
  tests/std_maps_tests.cpp
  tests/std_paths_tests.cpp
  tests/std_random_tests.cpp
  tests/std_tests.cpp
  tests/struct_tests.cpp
  tests/syntax_tests.cpp
  tests/test_block_tests.cpp
  tests/translation_tests.cpp
  tests/type_tests.cpp
  tests/typechecker_tests.cpp
  tests/value_copy_tests.cpp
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
add_test(NAME compiler_tests COMMAND compiler_tests)
endif()

install(TARGETS swa DESTINATION bin)
install(DIRECTORY std/ DESTINATION share/swa/std)
install(FILES LICENSE DESTINATION share/doc/swa)
set(CPACK_PACKAGE_NAME "swa")
set(CPACK_PACKAGE_VENDOR "Engagements")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_CONTACT "pathe.sene@gmail.com")
set(CPACK_PACKAGE_DESCRIPTION "A multi dialect compiler")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")

set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "clang | gcc, libc6-dev, libjansson-dev")
set(CPACK_DEBIAN_PACKAGE_SUGGESTS "libsqlite3-dev")
set(CPACK_DEBIAN_PACKAGE_SECTION "devel")

set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
set(CPACK_RPM_PACKAGE_LICENSE "GPL-3.0-only AND MIT")
set(CPACK_RPM_PACKAGE_REQUIRES "(clang or gcc), glibc-devel, jansson-devel")
set(CPACK_RPM_PACKAGE_SUGGESTS "sqlite-devel")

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
