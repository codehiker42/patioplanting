cmake_minimum_required(VERSION 3.20)
project(patioplanting VERSION 1.0 LANGUAGES CXX)

add_library(pp1CompilerOps INTERFACE)

target_compile_features(pp1CompilerOps
	INTERFACE cxx_std_23
)

add_library(patioplanting1 INTERFACE)

target_link_libraries(patioplanting1 INTERFACE pp1CompilerOps)

target_include_directories(patioplanting1 INTERFACE include)

enable_testing()
include(CTest)

add_subdirectory(tests)
