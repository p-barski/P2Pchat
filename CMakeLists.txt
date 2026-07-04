cmake_minimum_required(VERSION 3.22.1) # ubuntu 22.04 version
project(p2p_chat CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
  cxxopts
  GIT_REPOSITORY https://github.com/jarro2783/cxxopts.git
  GIT_TAG v3.3.1
)
FetchContent_MakeAvailable(cxxopts)

add_executable(p2pchat main.cpp)
target_link_libraries(p2pchat PRIVATE cxxopts::cxxopts pthread)
