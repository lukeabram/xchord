add_library(harmonist
    src/harmonist.cpp
)

target_include_directories(harmonist PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
