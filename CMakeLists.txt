cmake_minimum_required(VERSION 3.21)
project(JarvisGold VERSION 1.1.0 LANGUAGES CXX)

# Windows and Linux intentionally build the same approved Qt/QML interface.
add_subdirectory(linux)
