cmake_minimum_required(VERSION 3.20)
project(wwvb_sim C)
set(CMAKE_C_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -Wpedantic)
add_compile_options($<$<CONFIG:Debug>:-fsanitize=address,undefined>)
add_link_options($<$<CONFIG:Debug>:-fsanitize=address,undefined>)

add_executable(wwvb src/main.c src/wwvb.c)

enable_testing()
add_executable(test_wwvb test/test_wwvb.c src/wwvb.c)

target_include_directories(test_wwvb PRIVATE src)
add_test(NAME wwvb_encoder COMMAND test_wwvb)
# Tool: asks an NTP server (NRC Canada by default) for the official UTC time.
add_executable(ntp_time tools/ntp_time.c)
