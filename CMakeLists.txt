cmake_minimum_required(VERSION 4.0)
project(Onlab)

set(CMAKE_CXX_STANDARD 26)

add_executable(Onlab main.cpp
        fullerene_engine.h
        wrapper.cpp
        Fullerene_Chess.h
        Snake_Engine.h)
