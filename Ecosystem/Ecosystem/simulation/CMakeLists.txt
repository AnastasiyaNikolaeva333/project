add_library(simulation
    spatial_grid.cpp
    systems.cpp
    world.cpp
)

target_link_libraries(simulation PUBLIC ecs)

target_compile_features(simulation PUBLIC cxx_std_20)