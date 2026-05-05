add_library(mcv_imgproc
        src/histogram.cpp
        src/transform.cpp
)

target_include_directories(mcv_imgproc
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(mcv_imgproc PUBLIC mcv_core)


add_subdirectory(test)

