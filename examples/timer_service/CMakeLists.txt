add_executable(timer_service main.cpp)

# Linking to the libs below already brings their PUBLIC include dirs.
target_include_directories(timer_service PRIVATE
        ${CMAKE_SOURCE_DIR}/include                 # for <common/result.h> if main includes it
        ${CMAKE_SOURCE_DIR}/libeventloop/include    # for <core/...> headers
)

find_package(Threads REQUIRED)

target_link_libraries(timer_service PRIVATE
        libservice::service
        eventloop_core
        Threads::Threads
)
