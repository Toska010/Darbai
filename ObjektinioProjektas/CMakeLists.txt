cmake_minimum_required(VERSION 3.20)
project(SandelioValdymoSistema LANGUAGES CXX)

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

add_executable(sandelis Programa.cpp)
target_compile_features(sandelis PRIVATE cxx_std_20)
target_compile_definitions(sandelis PRIVATE
    SANDELIO_FAILAS=\"${CMAKE_CURRENT_SOURCE_DIR}/sandelis.txt\"
)
