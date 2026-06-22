add_library(dma-driver
    src/dma.cpp
)

target_include_directories(dma-driver PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(dma-driver PUBLIC stm32cubemx etl driver-interface
utilities)
