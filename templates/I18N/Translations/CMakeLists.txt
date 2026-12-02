# Translations - tłumaczenia z plików JSON (assets/lang/<kod>.json)
add_library(Translations STATIC
    src/Translations.cpp
)

target_include_directories(Translations
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(Translations PUBLIC cxx_std_17)
target_link_libraries(Translations PUBLIC nlohmann_json::nlohmann_json)
