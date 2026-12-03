cmake_minimum_required(VERSION 3.24)
project(FlightTimer VERSION 5.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
include(CTest)
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets OpenGL OpenGLWidgets Network Test)

option(FLIGHT_FETCH_ASSIMP "Build pinned Assimp when no installed package is available" ON)
find_package(assimp 5.3 QUIET CONFIG)
if(NOT assimp_FOUND)
  if(NOT FLIGHT_FETCH_ASSIMP)
    message(FATAL_ERROR "Assimp is required")
  endif()
  include(FetchContent)
  set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
  set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
  set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
  set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE)
  set(ASSIMP_BUILD_ALL_EXPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
  set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
  # Assimp 5.4.3, immutable source archive; checksum verified during implementation.
  FetchContent_Declare(assimp
    URL https://codeload.github.com/assimp/assimp/tar.gz/c35200e38ea8f058812b83de2ef32c6093b0ece2
    URL_HASH SHA256=300fd8614af364bc750706c2b33cb66dee2d99eeb5e10f38cc979ddc9b80051a
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  FetchContent_MakeAvailable(assimp)
endif()

add_library(flightcore STATIC
  native/core/Types.cpp native/core/Types.h
  native/core/RouteCatalog.cpp native/core/RouteCatalog.h
  native/core/LocalStore.cpp native/core/LocalStore.h
  native/core/SessionController.cpp native/core/SessionController.h)
target_include_directories(flightcore PUBLIC native)
target_link_libraries(flightcore PUBLIC Qt6::Core Qt6::Gui)

add_executable(FlightTimerApp WIN32
  native/main.cpp native/MainWindow.cpp native/MainWindow.h
  native/graphics/FlightSceneWidget.cpp native/graphics/FlightSceneWidget.h
  native/graphics/ModelLoader.cpp native/graphics/ModelLoader.h
  native/resources.qrc)
target_link_libraries(FlightTimerApp PRIVATE flightcore Qt6::Widgets Qt6::OpenGLWidgets Qt6::OpenGL Qt6::Network assimp::assimp)
if(MSVC)
  target_compile_options(flightcore PRIVATE /W4 /utf-8)
  target_compile_options(FlightTimerApp PRIVATE /W4 /utf-8)
else()
  target_compile_options(flightcore PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(FlightTimerApp PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(BUILD_TESTING)
  add_executable(flightcore_tests native/tests/CoreTests.cpp native/resources.qrc)
  target_link_libraries(flightcore_tests PRIVATE flightcore Qt6::Test)
  add_test(NAME flightcore COMMAND flightcore_tests)
  option(FLIGHT_GUI_TESTS "Enable interactive tests on a desktop OpenGL 3.3 capable display" OFF)
  if(FLIGHT_GUI_TESTS)
    add_executable(flightui_tests native/tests/UiTests.cpp
      native/MainWindow.cpp native/MainWindow.h
      native/graphics/FlightSceneWidget.cpp native/graphics/FlightSceneWidget.h
      native/graphics/ModelLoader.cpp native/graphics/ModelLoader.h native/resources.qrc)
    target_link_libraries(flightui_tests PRIVATE flightcore Qt6::Widgets Qt6::OpenGLWidgets Qt6::OpenGL Qt6::Test assimp::assimp)
    if(MSVC)
      target_compile_options(flightui_tests PRIVATE /utf-8)
    endif()
    add_test(NAME flightui COMMAND flightui_tests)
  endif()
endif()
install(TARGETS FlightTimerApp RUNTIME DESTINATION .)
