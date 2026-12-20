# Set the minimum required version of CMake (SFML 3.1.0 requires 3.28+)
cmake_minimum_required(VERSION 3.28)

# Name project and specify the language (C++)
project(image-gen VERSION 1.0 LANGUAGES CXX)

# Specify the C++ standard
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- SFML Setup ---
include(FetchContent)

# Default to static linking so SFML is bundled directly into the executable
# without needing to ship SFML DLLs alongside it (still overridable via CLI)
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)

# Disable unused SFML modules so their dependencies (ogg/vorbis/flac/mbedtls) aren't configured or built
set(SFML_BUILD_AUDIO OFF CACHE BOOL "Build SFML's Audio module" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "Build SFML's Network module" FORCE)

# Download SFML 3.1.0 directly from GitHub
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.1.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM
)
FetchContent_MakeAvailable(SFML)
# ------------------

# Create the executable
add_executable(image-gen
    src/main.cpp
    src/image-gen.cpp
)

# Tell CMake where to look for header files
target_include_directories(image-gen PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link SFML::Graphics (transitively links SFML::Window and SFML::System)
target_link_libraries(image-gen PRIVATE SFML::Graphics)
