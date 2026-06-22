add_library(utilities INTERFACE)
target_include_directories(utilities INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(utilities INTERFACE etl)