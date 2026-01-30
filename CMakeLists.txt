cmake_minimum_required(VERSION 3.18)

project(test_task LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Threads REQUIRED)

set(PROJECT_HEADER
    common/include/config.hpp
    common/include/heplers.hpp
    common/include/thread_pool.hpp
    common/include/unique_word_counter.hpp
    file_wrapping/include/file_handler.hpp
    file_wrapping/include/mapped_file.hpp
    file_wrapping/include/mmap_handler.hpp
    sharding/include/shard_helpers.hpp
    sharding/include/sharded_words_manager.hpp
    sharding/include/thread_local_storage.hpp
    )

set(PROJECT_SOURCE
    common/src/thread_pool.cpp
    common/src/unique_word_counter.cpp
    file_wrapping/src/file_handler.cpp
    file_wrapping/src/mapped_file.cpp
    file_wrapping/src/mmap_handler.cpp
    sharding/src/shard_helpers.cpp
    sharding/src/sharded_words_manager.cpp
    sharding/src/thread_local_storage.cpp
    main.cpp)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCE} ${PROJECT_HEADER})

target_link_libraries(${PROJECT_NAME}
    PRIVATE
    Threads::Threads
)

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_options(${PROJECT_NAME} PRIVATE
        -O3
        -march=native
        -funroll-loops
        -Wall -Wextra 
    )