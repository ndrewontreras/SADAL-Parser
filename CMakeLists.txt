cmake_minimum_required(VERSION 3.30)
project(PA3)

set(CMAKE_CXX_STANDARD 11)

add_executable(PA3 prog3.cpp lex.cpp lex.h parserInterp.h val.h
        val.cpp
        a_contreras_parser.cpp)
