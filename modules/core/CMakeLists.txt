add_library(mcv_core
    src/arithm.cpp
    src/mat.cpp
)

target_include_directories(mcv_core
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(mcv_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(mcv_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

