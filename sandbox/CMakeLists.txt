
add_executable(AetherSandbox
    src/main.cpp
)

target_link_libraries(AetherSandbox
    PRIVATE
        AetherEngine
)

target_compile_features(AetherSandbox PRIVATE cxx_std_20)
# Standalone ECS test executable.
# This does not initialize the Vulkan renderer or SDL window.
add_executable(AetherECSTest
    src/ecs_test.cpp
)

target_link_libraries(AetherECSTest
    PRIVATE
        AetherEngine
)

target_compile_features(AetherECSTest PRIVATE cxx_std_20)