cmake_minimum_required(VERSION 3.20)
project(project_KB CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- Sanitizers (before FetchContent so deps are instrumented) ----
option(ENABLE_TSAN "Build with ThreadSanitizer" OFF)
if (ENABLE_TSAN)
    add_compile_options(-fsanitize=thread -g -O1 -fno-omit-frame-pointer)
    add_link_options(-fsanitize=thread)
endif()

# ---- Dependencies ----
include(FetchContent)
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.11.0
    GIT_SHALLOW    TRUE
)

set(ABSL_PROPAGATE_CXX_STD ON)
FetchContent_Declare(
    Abseil
    GIT_REPOSITORY https://github.com/abseil/abseil-cpp.git
    GIT_TAG        20260817.0
    GIT_SHALLOW    TRUE
)

set(BUILD_TESTING OFF)
set(CURL_USE_LIBPSL OFF)
FetchContent_Declare(
    curl
    GIT_REPOSITORY https://github.com/curl/curl.git
    GIT_TAG        curl-8_24_0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(Catch2 Abseil curl)

find_package(Threads REQUIRED)
find_package(OpenSSL 3.0 REQUIRED)

# ---- Library ----
add_library(engine STATIC
    src/core/portfolio.cpp
    src/core/broker.cpp
    src/core/account.cpp
    src/network/api.cpp
    src/network/sig.cpp
    src/core/boundedbuffer.cpp
    src/network/websocket.cpp
    src/network/game_data.cpp
    src/network/network.cpp
)
target_include_directories(engine PUBLIC include)
target_link_libraries(engine PUBLIC
    Threads::Threads
    OpenSSL::SSL
    OpenSSL::Crypto
    absl::status
    absl::statusor
    absl::strings
    CURL::libcurl
)

# ---- Application ----
add_executable(main
    src/core/main.cpp
)
target_link_libraries(main PRIVATE engine)

# ---- Tests ----
add_executable(tests
    tests/test_broker.cpp
)
target_link_libraries(tests PRIVATE engine Catch2::Catch2WithMain)

enable_testing()
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(tests
    DISCOVERY_MODE PRE_TEST
    PROPERTIES
        TIMEOUT 60
        ENVIRONMENT "TSAN_OPTIONS=halt_on_error=1:second_deadlock_stack=1"
)