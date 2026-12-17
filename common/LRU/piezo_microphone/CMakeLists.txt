add_library(lru-piezo-microphone
    src/piezo_microphone.cpp
)

target_include_directories(lru-piezo-microphone PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(lru-piezo-microphone PUBLIC stm32cubemx etl lru-interface adc-driver)
