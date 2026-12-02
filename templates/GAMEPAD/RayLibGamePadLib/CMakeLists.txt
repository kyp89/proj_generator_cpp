# RayLibGamePadLib - mapowanie klawiatury / myszy / padów (Xbox, PlayStation) na nazwane akcje
add_library(RayLibGamePadLib STATIC
    src/RayLibGamePadLib.cpp
)

target_include_directories(RayLibGamePadLib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(RayLibGamePadLib PUBLIC cxx_std_17)
target_link_libraries(RayLibGamePadLib PUBLIC raylib)
