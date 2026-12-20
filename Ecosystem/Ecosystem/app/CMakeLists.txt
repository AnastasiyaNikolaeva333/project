find_package(SFML 3 COMPONENTS Graphics Window System REQUIRED)

add_executable(Ecosystem
    main.cpp
    app.cpp
    renderer.cpp
)

target_link_libraries(Ecosystem PRIVATE
    ecs
    simulation
    SFML::Graphics
    SFML::Window
    SFML::System
)

target_compile_features(Ecosystem PRIVATE cxx_std_20)