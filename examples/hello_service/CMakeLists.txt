add_executable(hello_service main.cpp)
target_link_libraries(hello_service PRIVATE libservice::service)
target_include_directories(hello_service PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../../libservice/include)
