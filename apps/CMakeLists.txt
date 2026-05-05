add_executable(mcv
        main.cpp
)

target_link_libraries(mcv PRIVATE mcv_imgproc mcv_imgcodecs)

