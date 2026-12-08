cmake_minimum_required(VERSION 3.15)
include(pico_sdk_import.cmake)
project(321_audio_recorder)
pico_sdk_init()
add_subdirectory(../libs ${CMAKE_BINARY_DIR}/libs)
target_compile_definitions(profiling PUBLIC PROFILING_ENABLED=1)
add_library(platform STATIC platform/platform.c)
target_include_directories(platform PUBLIC platform)
target_link_libraries(platform PRIVATE pico_stdlib hardware_adc hardware_pwm hardware_dma)
add_library(logic STATIC logic/api/api.c logic/api/api-callbacks.c logic/led-task/led-task.c
    logic/button-task/button-task.c logic/pi-task/pi-task.c logic/block-task/block-task.c logic/stream-task/stream-task.c)
target_include_directories(logic PUBLIC logic/stream-task logic/api logic/block-task logic/led-task logic/button-task logic/pi-task PRIVATE .)
target_link_libraries(logic PUBLIC stdio-text-protocol PRIVATE device profiling systime platform)
target_compile_options(logic PRIVATE -Wall)
add_executable(${PROJECT_NAME} main.c)
target_link_libraries(${PROJECT_NAME} PRIVATE logic platform profiling logging device pico_stdlib)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall)
pico_enable_stdio_usb(${PROJECT_NAME} 1)
pico_enable_stdio_uart(${PROJECT_NAME} 0)
pico_add_extra_outputs(${PROJECT_NAME})


target_sources(logic PRIVATE logic/telemetry-task/telemetry-task.c)
target_include_directories(logic PUBLIC logic/telemetry-task)




