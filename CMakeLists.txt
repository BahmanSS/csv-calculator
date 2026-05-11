cmake_minimum_required(VERSION 3.10)
project(csvreader LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3 -Wall -Wextra")

add_executable(csvreader app/main.c app/hash_map.c app/csv_reader.c)
