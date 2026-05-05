add_library(mcv_core
        src/mat.cpp
)

target_include_directories(mcv_core
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)


