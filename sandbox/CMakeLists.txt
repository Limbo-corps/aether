
add_executable(AetherSandbox
    src/main.cpp
)

target_link_libraries(AetherSandbox
    PRIVATE
        AetherEngine
)

target_compile_features(AetherSandbox PRIVATE cxx_std_20)

