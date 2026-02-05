cmake_minimum_required(VERSION 3.22.1)

project("aubio_tuner")

set(OBOE_DIR ${CMAKE_SOURCE_DIR}/oboe)
message("OBOE_DIR = " ${OBOE_DIR})

add_subdirectory(${OBOE_DIR})
include_directories(${OBOE_DIR}/include)
add_library(aubio SHARED IMPORTED)

set_target_properties(aubio PROPERTIES
        IMPORTED_LOCATION
        ${CMAKE_SOURCE_DIR}/aubio/lib/${ANDROID_ABI}/libaubio.so
        INTERFACE_INCLUDE_DIRECTORIES
        ${CMAKE_SOURCE_DIR}/aubio/include
)

add_library(${CMAKE_PROJECT_NAME} SHARED
        # List C/C++ source files with relative paths to this CMakeLists.txt.
        native-lib.cpp
        AudioEngine.cpp
        Spectrum.cpp
        SpectrumGlobals.cpp)

target_link_libraries(${CMAKE_PROJECT_NAME}
        # List libraries link to the target library
        aubio
        oboe
        android
        log)