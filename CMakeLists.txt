cmake_minimum_required(VERSION 3.16)
project(geocoder LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(GDAL REQUIRED)
find_package(Threads REQUIRED)

file(GLOB_RECURSE GEOCODER_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
# Remove main.cpp from library/test sources if you add unit tests later
list(FILTER GEOCODER_SOURCES EXCLUDE REGEX ".*main\\.cpp$")

add_library(geocoder_core STATIC
    ${GEOCODER_SOURCES}
)

target_include_directories(geocoder_core
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(geocoder_core
    PUBLIC
        GDAL::GDAL
        Threads::Threads
)

add_executable(geocoder
    "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp"
)

target_link_libraries(geocoder
    PRIVATE
        geocoder_core
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(geocoder_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(geocoder PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(geocoder PRIVATE -Wall -Wextra -Wpedantic)
endif()