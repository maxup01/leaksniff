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
