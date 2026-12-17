add_library(lru-microphone
    src/microphone.cpp
)

target_include_directories(lru-microphone PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(lru-microphone PUBLIC stm32cubemx etl lru-interface dma-driver)
