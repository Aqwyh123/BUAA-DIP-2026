add_executable(mcv_test_imgproc_core
        test_imgproc.cpp
)

target_link_libraries(mcv_test_imgproc_core PRIVATE mcv_imgproc mcv_imgcodecs)

add_test(NAME mcv_test_imgproc_core COMMAND mcv_test_imgproc_core)

