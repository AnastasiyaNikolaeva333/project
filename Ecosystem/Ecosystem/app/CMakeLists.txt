find_package(SFML 2.6 COMPONENTS graphics window system REQUIRED)

add_executable(Ecosystem
    Main.cpp
    App.cpp
    Renderer.cpp
)

target_link_libraries(Ecosystem PRIVATE
    ecs
    simulation
    sfml-graphics
    sfml-window
    sfml-system
)

target_compile_features(Ecosystem PRIVATE cxx_std_20)
