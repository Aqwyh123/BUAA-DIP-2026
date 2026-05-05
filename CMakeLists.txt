cmake_minimum_required(VERSION 3.20)
project(MCV LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
	add_compile_options(/W4 /permissive- /WX)
else()
	add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

enable_testing()
add_subdirectory(modules)
add_subdirectory(apps)
