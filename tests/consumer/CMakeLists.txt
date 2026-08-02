cmake_minimum_required(VERSION 3.21)
project(MakotoConsumer LANGUAGES CXX)

find_package(MakotoEngine 1 CONFIG REQUIRED)
add_executable(makoto-consumer main.cpp)
target_link_libraries(makoto-consumer PRIVATE Makoto::Engine)
target_compile_features(makoto-consumer PRIVATE cxx_std_20)

