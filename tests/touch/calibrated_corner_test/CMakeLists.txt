cmake_minimum_required(VERSION 3.16)

set(PROJECT_VER "0.1.0-touch-calibrated-corner-validation")
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/../../../components"
    "${CMAKE_CURRENT_LIST_DIR}/../../../managed_components"
)
set(SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(room-comfort-console-touch-calibrated-corner-test)
