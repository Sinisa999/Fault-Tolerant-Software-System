cmake_minimum_required(VERSION 3.16)
project(fault_tolerant_pid VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Tip build-a" FORCE)
endif()

if(MSVC)
  add_compile_options(/W4 /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(ftpid_core STATIC
  src/config.cpp
  src/controller.cpp
  src/csv_logger.cpp
  src/event_log.cpp
  src/motor.cpp
  src/periodic_timer.cpp
  src/pid.cpp
  src/protection/checkpoint.cpp
  src/protection/crc.cpp
  src/protection/input_validation.cpp
  src/protection/recovery_blocks.cpp
  src/protection/watchdog.cpp
  src/setpoint.cpp
  src/test_fault.cpp
  src/worker.cpp)
target_include_directories(ftpid_core PUBLIC include)
if(MINGW)
  target_link_options(ftpid_core PUBLIC -static)
endif()

add_executable(ftpid src/main.cpp)
target_link_libraries(ftpid PRIVATE ftpid_core)

enable_testing()
foreach(name motor pid setpoint config system checkpoint protection)
  add_executable(test_${name} tests/test_${name}.cpp)
  target_link_libraries(test_${name} PRIVATE ftpid_core)
  add_test(NAME ${name} COMMAND test_${name})
endforeach()

find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  add_test(NAME processes
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_processes.py $<TARGET_FILE:ftpid>)
endif()
