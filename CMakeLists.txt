cmake_minimum_required(VERSION 3.15)
project(WeatherApp LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(CURL REQUIRED)
include(FetchContent)
FetchContent_Declare(
pugixml
GIT_REPOSITORY https://github.com/zeux/pugixml.git
GIT_TAG        v1.14 # Use a specific, stable version
)
FetchContent_MakeAvailable(pugixml)
add_executable(weather_app main.cpp)
target_link_libraries(weather_app
PRIVATE
# Link against the libcurl target found by find_package
CURL::libcurl
# Link against the pugixml target created by FetchContent
pugixml
)
target_include_directories(weather_app PRIVATE ${pugixml_SOURCE_DIR})