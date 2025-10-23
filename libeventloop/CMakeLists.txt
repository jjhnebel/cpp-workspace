cmake_minimum_required(VERSION 3.30)
project(eventloop_study)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(ZMQ REQUIRED libzmq)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${ZMQ_INCLUDE_DIRS})

# Add compile options
add_compile_options(-Wall -Wextra -g)

# Core lib
add_library(eventloop_core STATIC
        src/core/event_loop.cpp
        src/core/composite_event_source.cpp
        src/timers/simple_timer.cpp
        src/io/signal_handler.cpp
        src/messaging/simple_publisher.cpp
        src/messaging/simple_subscriber.cpp
        src/messaging/endpoint.cpp
)
target_include_directories(eventloop_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include ${ZMQ_INCLUDE_DIRS})
target_compile_options(eventloop_core PRIVATE -Wall -Wextra -g)
find_package(Threads REQUIRED)
target_link_libraries(eventloop_core PUBLIC ${ZMQ_LIBRARIES} Threads::Threads)

# 01_basic_timer
add_executable(multiple_timers examples/01_basic_timer/multiple_timers.cpp)
target_link_libraries(multiple_timers PRIVATE eventloop_core)

add_executable(oneshot_timer examples/01_basic_timer/oneshot_timer.cpp)
target_link_libraries(oneshot_timer PRIVATE eventloop_core)

add_executable(clock_types examples/01_basic_timer/clock_types.cpp)
target_link_libraries(clock_types PRIVATE eventloop_core)

# 02_signal_handling
add_executable(signal_example examples/02_signal_handling/signal_example.cpp)
target_link_libraries(signal_example PRIVATE eventloop_core)

# 03_composite_sources
add_executable(composite_example examples/03_composite_sources/composite_example.cpp)
target_link_libraries(composite_example PRIVATE eventloop_core)

# 04_zmq_messaging
add_executable(pubsub_example examples/04_zmq_messaging/pubsub_example.cpp)
target_link_libraries(pubsub_example PRIVATE eventloop_core)

add_executable(endpoint_example examples/04_zmq_messaging/endpoint_example.cpp)
target_link_libraries(endpoint_example PRIVATE eventloop_core)

# 05_chat_application
add_executable(chat_server examples/05_chat_application/chat_server.cpp)
target_link_libraries(chat_server PRIVATE eventloop_core)

add_executable(chat_client examples/05_chat_application/chat_client.cpp)
target_link_libraries(chat_client PRIVATE eventloop_core)
