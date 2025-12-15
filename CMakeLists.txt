cmake_minimum_required(VERSION 3.11)
project(security-tui
    LANGUAGES CXX
    VERSION 1.0.0
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Fetch FTXUI
FetchContent_Declare(ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/ftxui
    GIT_TAG v5.0.0
)

FetchContent_GetProperties(ftxui)
if(NOT ftxui_POPULATED)
    FetchContent_Populate(ftxui)
    add_subdirectory(${ftxui_SOURCE_DIR} ${ftxui_BINARY_DIR} EXCLUDE_FROM_ALL)
endif()

# Create original executable
add_executable(security-tui security-tui.cpp)

# Link FTXUI libraries
target_link_libraries(security-tui
    PRIVATE ftxui::screen
    PRIVATE ftxui::dom
    PRIVATE ftxui::component
)

# Create firewall-integrated executable (main version)
add_executable(security-firewall security-tui-firewall.cpp)

# Link FTXUI libraries
target_link_libraries(security-firewall
    PRIVATE ftxui::screen
    PRIVATE ftxui::dom
    PRIVATE ftxui::component
)

# Installation
install(TARGETS security-tui security-firewall DESTINATION bin)
