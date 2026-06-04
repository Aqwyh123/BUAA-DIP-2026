add_library(mcv_imgcodecs
        src/loadsave.cpp
        src/grfmt_bmp.cpp
        src/grfmt_jpeg.cpp
        src/grfmt_pxm.cpp
)

target_include_directories(mcv_imgcodecs
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(mcv_imgcodecs PUBLIC mcv_core)


add_subdirectory(test)

