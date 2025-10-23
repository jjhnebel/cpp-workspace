cmake_minimum_required(VERSION 3.16)
project(cpp_workspace LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- clang-format targets ----
option(ENABLE_FORMAT_TARGET "Add 'format' and 'format-check' targets" ON)
if (ENABLE_FORMAT_TARGET)
    find_program(CLANG_FORMAT_EXE
            NAMES clang-format clang-format-18 clang-format-17 clang-format-16
            clang-format-15 clang-format-14 clang-format-13 clang-format-12
            clang-format-11 clang-format-10
    )
    if (CLANG_FORMAT_EXE)
        file(GLOB_RECURSE FORMAT_SOURCES
                ${CMAKE_SOURCE_DIR}/libservice/*.[ch]pp
                ${CMAKE_SOURCE_DIR}/libservice/*.h
                ${CMAKE_SOURCE_DIR}/libeventloop/*.[ch]pp
                ${CMAKE_SOURCE_DIR}/libeventloop/*.h
                ${CMAKE_SOURCE_DIR}/examples/*.[ch]pp
                ${CMAKE_SOURCE_DIR}/examples/*.h
                ${CMAKE_SOURCE_DIR}/include/*.[ch]pp
                ${CMAKE_SOURCE_DIR}/include/*.h
        )
        add_custom_target(format
                COMMAND ${CLANG_FORMAT_EXE} -i -style=file ${FORMAT_SOURCES}
                COMMENT "Running clang-format on sources"
        )
        add_custom_target(format-check
                COMMAND ${CLANG_FORMAT_EXE} --dry-run --Werror -style=file ${FORMAT_SOURCES}
                COMMENT "Checking formatting with clang-format (no changes)"
        )
    else()
        message(STATUS "clang-format not found; 'format' targets not created")
    endif()
endif()

# Header-only target for shared includes
add_library(common_headers INTERFACE)
target_include_directories(common_headers INTERFACE ${CMAKE_SOURCE_DIR}/include)

# Each lib owns its own build/export
add_subdirectory(libeventloop)   # expects it defines eventloop target(s)
add_subdirectory(libservice)     # defines libservice::service

add_subdirectory(examples/hello_service)
add_subdirectory(examples/timer_service)
