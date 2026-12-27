add_executable(Tests
    ${CMAKE_CURRENT_SOURCE_DIR}/Tests.cpp
)

target_include_directories(Tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../Ecosystem
)

target_link_libraries(Tests PRIVATE
    simulation
)

target_compile_features(Tests PRIVATE cxx_std_20)