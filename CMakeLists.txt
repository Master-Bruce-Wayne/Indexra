cmake_minimum_required(VERSION 3.10)
project(Indexra VERSION 1.1 LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -Wall -Wextra -Wpedantic")

# Core library
add_library(indexra_core
    src/tokenizer.cpp
    src/stemmer.cpp
    src/inverted_index.cpp
    src/query_processor.cpp
    src/ranking_engine.cpp
    src/semantic_index.cpp
    src/embedder.cpp
    src/trie.cpp
)
target_include_directories(indexra_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(indexra_core PRIVATE INDEXRA_EMBED_SCRIPT="${CMAKE_CURRENT_SOURCE_DIR}/scripts/onnx_embed.py")

# Executable
add_executable(indexra src/main.cpp)
target_link_libraries(indexra PRIVATE indexra_core)

if(BUILD_TESTING)
    add_executable(stemmer_tests tests/stemmer_tests.cpp)
    target_link_libraries(stemmer_tests PRIVATE indexra_core)
    add_test(NAME stemmer_tests COMMAND stemmer_tests)
    add_executable(rrf_tests tests/rrf_tests.cpp)
    target_link_libraries(rrf_tests PRIVATE indexra_core)
    add_test(NAME rrf_tests COMMAND rrf_tests)
    add_executable(semantic_index_tests tests/semantic_index_tests.cpp)
    target_link_libraries(semantic_index_tests PRIVATE indexra_core)
    add_test(NAME semantic_index_tests COMMAND semantic_index_tests)
endif()
