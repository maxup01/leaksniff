cmake_minimum_required(VERSION 3.30)

project(detector CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(detector SHARED src/detector.cpp src/allocation_table.cpp)
set_target_properties(detector PROPERTIES PREFIX "")
target_link_libraries(detector PRIVATE ${CMAKE_DL_LIBS})
target_include_directories(detector PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

install(TARGETS detector LIBRARY DESTINATION lib)

# Off by default so a plain `python3 install.py` needs no network access.
# Enable with: cmake -S . -B build -DLEAKSNIFF_BUILD_TESTS=ON
option(LEAKSNIFF_BUILD_TESTS "Build the unit tests" OFF)

if(LEAKSNIFF_BUILD_TESTS)
    include(FetchContent)

    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE
        SYSTEM
        EXCLUDE_FROM_ALL
    )
 
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

    FetchContent_MakeAvailable(googletest)

    enable_testing()
    include(GoogleTest)
endif()
