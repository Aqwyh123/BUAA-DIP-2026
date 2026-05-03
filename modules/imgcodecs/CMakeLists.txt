add_library(mcv_imgcodecs
    src/loadsave.cpp
)

target_include_directories(mcv_imgcodecs
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(mcv_imgcodecs PUBLIC mcv_core)

if(MSVC)
    target_compile_options(mcv_imgcodecs PRIVATE /W4 /permissive-)
else()
    target_compile_options(mcv_imgcodecs PRIVATE -Wall -Wextra -Wpedantic)
endif()

