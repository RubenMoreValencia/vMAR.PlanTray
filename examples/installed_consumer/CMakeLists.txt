cmake_minimum_required(VERSION 3.21)
project(vmar_plantray_external_consumer LANGUAGES C)

find_package(vmar_plantray CONFIG REQUIRED)
add_executable(plantray_external_consumer main.c)
target_link_libraries(plantray_external_consumer PRIVATE vmar::plantray)
target_compile_features(plantray_external_consumer PRIVATE c_std_23)
target_compile_options(plantray_external_consumer PRIVATE -Wall -Wextra -Werror -pedantic)
