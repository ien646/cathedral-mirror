set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CATHEDRAL_LINUX_FORCE_X11)
    add_compile_definitions(CATHEDRAL_LINUX_PLATFORM_X11)
endif()

if(MSVC)
    add_compile_options(
            /W4
            /wd4702 #unreachable warnings on [[noreturn]] calls
    )
else()
    add_compile_options(
            -Wall
            -Wpedantic
            -freflection
    )
endif()

add_subdirectory(cathedral-editor)
add_subdirectory(cathedral-standalone)