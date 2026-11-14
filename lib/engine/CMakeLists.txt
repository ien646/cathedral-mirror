set(TARGET_NAME cathedral-engine)

file(GLOB_RECURSE TARGET_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src *.cpp)

add_library(${TARGET_NAME} ${TARGET_SOURCES})

set_target_properties(${TARGET_NAME} PROPERTIES
    CXX_SCAN_FOR_MODULES OFF
)

target_include_directories(${TARGET_NAME} PUBLIC include)

target_link_libraries(${TARGET_NAME} PUBLIC
    cathedral-core
    cathedral-gfx
    cathedral-resources
    glm
    happly
    OpenMP::OpenMP_CXX
    stb_dxt
    stb_truetype

    SDL3::Headers
)

if (CATHEDRAL_PCH)
    target_precompile_headers(${TARGET_NAME} PUBLIC
            <cathedral/core.hpp>

            <algorithm>
            <array>
            <cstddef>
            <cstdint>
            <filesystem>
            <format>
            <functional>
            <memory>
            <optional>
            <ranges>
            <string>
            <variant>
            <vector>

            <magic_enum.hpp>
    )
endif ()