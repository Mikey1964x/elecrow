cmake_minimum_required(VERSION 3.22)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# Only build what main actually depends on; keeps builds fast.
idf_build_set_property(MINIMAL_BUILD ON)
project(crowpanel_starter)
