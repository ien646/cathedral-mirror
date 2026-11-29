set(TARGET_NAME cathedral-standalone)

add_executable(${TARGET_NAME}
        "src/main.cpp"
)

target_link_libraries(${TARGET_NAME} PRIVATE
        libien

        cathedral-core
        cathedral-gfx
        cathedral-project
        cathedral-script
        cathedral-sdl
)

target_include_directories(${TARGET_NAME} PRIVATE "include")