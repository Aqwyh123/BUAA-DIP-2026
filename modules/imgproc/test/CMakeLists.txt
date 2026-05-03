add_executable(mcv_imgproc_tests
    test_imgproc.cpp
)

target_link_libraries(mcv_imgproc_tests PRIVATE mcv_imgproc mcv_imgcodecs)

add_test(NAME mcv_imgproc_tests COMMAND mcv_imgproc_tests)

