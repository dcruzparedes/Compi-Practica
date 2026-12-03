cmake_minimum_required(VERSION 3.20)
project(Lexer1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(${PROJECT_NAME} Main.cpp Lexer.cpp Lexer.hpp)
add_executable(ParserTest ParserMain.cpp Parser.cpp Lexer.cpp)
add_executable(SemanticTest SemanticMain.cpp Lexer.cpp)

foreach(tgt ${PROJECT_NAME} ParserTest SemanticTest)
  if(MSVC)
    target_compile_options(${tgt} PRIVATE /W4)
  else()
    target_compile_options(${tgt} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endforeach()