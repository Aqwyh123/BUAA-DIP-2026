add_executable(mcv_test_imgcodecs_grfmt_bmp
        test_bmp.cpp
)

target_link_libraries(mcv_test_imgcodecs_grfmt_bmp PRIVATE mcv_imgcodecs)

add_test(NAME mcv_test_imgcodecs_grfmt_bmp COMMAND mcv_test_imgcodecs_grfmt_bmp)

add_executable(mcv_test_imgcodecs_grfmt_pxm
        test_pxm.cpp
)

target_link_libraries(mcv_test_imgcodecs_grfmt_pxm PRIVATE mcv_imgcodecs)

add_test(NAME mcv_test_imgcodecs_grfmt_pxm COMMAND mcv_test_imgcodecs_grfmt_pxm)

add_executable(mcv_test_imgcodecs_grfmt_jpeg
        test_jpeg.cpp
)

target_link_libraries(mcv_test_imgcodecs_grfmt_jpeg PRIVATE mcv_imgcodecs)

add_test(NAME mcv_test_imgcodecs_grfmt_jpeg COMMAND mcv_test_imgcodecs_grfmt_jpeg)

