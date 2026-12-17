add_library(tmc2209-driver
    src/tmc2209.cpp
)

target_include_directories(tmc2209-driver PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(tmc2209-driver PUBLIC stm32cubemx etl)
