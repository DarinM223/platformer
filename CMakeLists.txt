cmake_minimum_required(VERSION 3.5)
project(platformer)

include_directories(include/)
file(GLOB_RECURSE sources src/main.c)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Werror -Wpedantic -g -fsanitize=address,leak,undefined")
set(CMAKE_C_STANDARD 11)

add_executable(platformer ${sources})