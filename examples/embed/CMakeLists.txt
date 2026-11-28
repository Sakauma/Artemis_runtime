cmake_minimum_required(VERSION 3.16)
project(artemis_embed_example CXX)

# Consume the engine as an installed package (see the repository README):
#   cmake -S . -B build -DCMAKE_PREFIX_PATH=<install prefix>
find_package(artemis_runtime 0.1 REQUIRED)

add_executable(embed main.cpp)
target_link_libraries(embed PRIVATE artemis::core)
