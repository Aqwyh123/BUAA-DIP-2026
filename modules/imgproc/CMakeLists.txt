add_library(mcv_imgproc
    src/histogram.cpp
)

target_include_directories(mcv_imgproc
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(mcv_imgproc PUBLIC mcv_core)

if(MSVC)
    target_compile_options(mcv_imgproc PRIVATE /W4 /permissive-)
else()
    target_compile_options(mcv_imgproc PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_subdirectory(test)

