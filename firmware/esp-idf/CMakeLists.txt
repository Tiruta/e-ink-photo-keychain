# Keychain firmware, ESP-IDF build (firmware spec 0.5, C1/C21).
cmake_minimum_required(VERSION 3.22)

set(PROJECT_VER "0.5-idf.1")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# Only the components main needs, as in the captive_portal example (C18).
idf_build_set_property(MINIMAL_BUILD ON)
project(keychain)
