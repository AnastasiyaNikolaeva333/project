find_package(SFML 3 COMPONENTS Graphics Window System REQUIRED)

add_executable(Ecosystem
    main.cpp
    App.cpp
    Renderer.cpp
)

target_link_libraries(Ecosystem PRIVATE
    ecs
    simulation
    SFML::Graphics
    SFML::Window
    SFML::System
)

add_dependencies(Ecosystem simulation)

target_compile_features(Ecosystem PRIVATE cxx_std_20)