cmake_minimum_required(VERSION 3.16)

project(MySearchEngine LANGUAGES CXX)

include(CTest)

add_library(mysearchengine_lib
    src/document_store.cpp
    src/engine.cpp
    src/inverted_index.cpp
    src/repl.cpp
    src/spellchecker.cpp
    src/text_processor.cpp
)
target_include_directories(mysearchengine_lib PUBLIC include)
target_compile_features(mysearchengine_lib PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(mysearchengine_lib PUBLIC /utf-8)
    target_compile_options(mysearchengine_lib PRIVATE /W4 /permissive-)
else()
    target_compile_options(mysearchengine_lib PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(MySearchEngine src/main.cpp)
target_link_libraries(MySearchEngine PRIVATE mysearchengine_lib)

if(BUILD_TESTING)
    add_executable(mysearchengine_tests tests/test_main.cpp)
    target_link_libraries(mysearchengine_tests PRIVATE mysearchengine_lib)
    add_test(NAME mysearchengine_tests COMMAND mysearchengine_tests)
endif()
