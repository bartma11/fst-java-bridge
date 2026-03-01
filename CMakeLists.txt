cmake_minimum_required(VERSION 3.10)
project(fst_bridge)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Use OpenMP if available (matches fstlib)
find_package(OpenMP)
if (OPENMP_FOUND)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${OpenMP_EXE_LINKER_FLAGS}")
endif()

# Path to fstlib root
set(FSTLIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../fst/fstlib")

# Add compression libraries from fstlib
add_subdirectory(${FSTLIB_DIR}/ext/lz4 ${CMAKE_CURRENT_BINARY_DIR}/lz4)
add_subdirectory(${FSTLIB_DIR}/ext/zstd ${CMAKE_CURRENT_BINARY_DIR}/zstd)

# Disable zstd ASM optimizations (the ASM source is not included in fstlib's zstd CMakeLists)
target_compile_definitions(libzstd PRIVATE ZSTD_DISABLE_ASM)

# Build fstlib (libfst static library)
set(libfst_SRCS
    ${FSTLIB_DIR}/lib/fst/compression/compression.cpp
    ${FSTLIB_DIR}/lib/fst/compression/compressor.cpp
    ${FSTLIB_DIR}/lib/fst/interface/openmphelper.cpp
    ${FSTLIB_DIR}/lib/fst/interface/fststore.cpp
    ${FSTLIB_DIR}/lib/fst/logical/logical_v10.cpp
    ${FSTLIB_DIR}/lib/fst/integer/integer_v8.cpp
    ${FSTLIB_DIR}/lib/fst/byte/byte_v12.cpp
    ${FSTLIB_DIR}/lib/fst/byteblock/byteblock_v13.cpp
    ${FSTLIB_DIR}/lib/fst/double/double_v9.cpp
    ${FSTLIB_DIR}/lib/fst/character/character_v6.cpp
    ${FSTLIB_DIR}/lib/fst/factor/factor_v7.cpp
    ${FSTLIB_DIR}/lib/fst/blockstreamer/blockstreamer_v2.cpp
    ${FSTLIB_DIR}/lib/fst/integer64/integer64_v11.cpp
)

add_library(fst_static STATIC ${libfst_SRCS})
target_link_libraries(fst_static liblz4 libzstd)
target_include_directories(fst_static PUBLIC ${FSTLIB_DIR}/lib/fst)

# Build fsttable (used for column adapters)
add_library(fsttable_static STATIC ${FSTLIB_DIR}/lib/fsttable/fsttable.cpp)
target_link_libraries(fsttable_static fst_static)
target_include_directories(fsttable_static PUBLIC ${FSTLIB_DIR}/lib/fsttable)

# Build the bridge shared library
add_library(fstbridge SHARED fst_java_bridge.cpp)
target_link_libraries(fstbridge fsttable_static fst_static)
target_include_directories(fstbridge PRIVATE
    ${FSTLIB_DIR}/lib/fst
    ${FSTLIB_DIR}/lib/fsttable
)

# Install the shared library to a known location
install(TARGETS fstbridge DESTINATION lib)
