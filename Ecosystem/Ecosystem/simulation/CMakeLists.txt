add_library(simulation
    SpatialGrid.cpp
    Systems.cpp
    World.cpp
)

target_link_libraries(simulation PUBLIC ecs)

target_compile_features(simulation PUBLIC cxx_std_20)
