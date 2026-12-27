cmake_minimum_required(VERSION 3.22)

# Clang unless told otherwise (-DCMAKE_CXX_COMPILER=... or CXX=...). It works out function arguments from left to
# right, as Apple's compiler does; the city is grown from random numbers drawn in that order, see .claude/plan.md.
if(NOT CMAKE_CXX_COMPILER AND NOT DEFINED ENV{CXX})
  find_program(CLANGXX clang++)
  if(CLANGXX)
    set(CMAKE_CXX_COMPILER ${CLANGXX})
  endif()
endif()

project(gridlock02 LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Release, Debug or RelWithDebInfo" FORCE)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "-O2")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(WARNING "Built with ${CMAKE_CXX_COMPILER_ID} instead of Clang: the game runs, but the random details of the city differ.")
endif()

option(GRIDLOCK_TESTS "Build the test program (tests/harness.cpp)" OFF)
option(GRIDLOCK_EXACT "For comparing two versions: the compiler may not round what it works out beforehand differently" OFF)
set(GRIDLOCK_SANITIZE "" CACHE STRING "Sanitizers to build with, e.g. address,undefined or thread")

find_package(PkgConfig REQUIRED)
find_package(SDL3 REQUIRED CONFIG)
find_package(OpenGL REQUIRED COMPONENTS OpenGL)
find_package(Threads REQUIRED)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)
pkg_check_modules(FREETYPE REQUIRED IMPORTED_TARGET freetype2)

file(GLOB FONTS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/assets/fonts/*.ttf)
add_custom_command(
  OUTPUT ${CMAKE_BINARY_DIR}/fonts.cpp
  COMMAND ${CMAKE_COMMAND} -DOUT=${CMAKE_BINARY_DIR}/fonts.cpp -DDIR=${CMAKE_SOURCE_DIR}/assets/fonts
          -P ${CMAKE_SOURCE_DIR}/cmake/fonts.cmake
  DEPENDS ${FONTS} ${CMAKE_SOURCE_DIR}/cmake/fonts.cmake
  COMMENT "Packing the typefaces"
  VERBATIM)
file(GLOB MODELS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/assets/models/*.car ${CMAKE_SOURCE_DIR}/assets/models/*.man)
add_custom_command(
  OUTPUT ${CMAKE_BINARY_DIR}/models.cpp
  COMMAND ${CMAKE_COMMAND} -DOUT=${CMAKE_BINARY_DIR}/models.cpp -DDIR=${CMAKE_SOURCE_DIR}/assets/models
          -P ${CMAKE_SOURCE_DIR}/cmake/models.cmake
  DEPENDS ${MODELS} ${CMAKE_SOURCE_DIR}/cmake/models.cmake
  COMMENT "Packing the models"
  VERBATIM)
file(GLOB SURFACES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/assets/surfaces/*.jpg)
add_custom_command(
  OUTPUT ${CMAKE_BINARY_DIR}/surfaces.cpp
  COMMAND ${CMAKE_COMMAND} -DOUT=${CMAKE_BINARY_DIR}/surfaces.cpp -DDIR=${CMAKE_SOURCE_DIR}/assets/surfaces
          -P ${CMAKE_SOURCE_DIR}/cmake/surfaces.cmake
  DEPENDS ${SURFACES} ${CMAKE_SOURCE_DIR}/cmake/surfaces.cmake
  COMMENT "Listing the surfaces"
  VERBATIM)
add_library(common INTERFACE)
target_include_directories(common INTERFACE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(common INTERFACE SDL3::SDL3 OpenGL::OpenGL PkgConfig::CAIRO PkgConfig::FREETYPE Threads::Threads)
if(GRIDLOCK_EXACT)
  target_compile_options(common INTERFACE -ffp-contract=off -fno-builtin)
endif()
if(GRIDLOCK_SANITIZE)
  target_compile_options(common INTERFACE -fsanitize=${GRIDLOCK_SANITIZE} -fno-omit-frame-pointer -g)
  target_link_options(common INTERFACE -fsanitize=${GRIDLOCK_SANITIZE})
endif()

# Everything but the window. A new file in src/ is found by itself.
file(GLOB_RECURSE MODULES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
list(REMOVE_ITEM MODULES ${CMAKE_SOURCE_DIR}/src/main.cpp ${CMAKE_SOURCE_DIR}/src/platform/window.cpp)
add_library(game OBJECT ${MODULES} ${CMAKE_BINARY_DIR}/fonts.cpp ${CMAKE_BINARY_DIR}/models.cpp ${CMAKE_BINARY_DIR}/surfaces.cpp)
set_source_files_properties(${CMAKE_BINARY_DIR}/surfaces.cpp PROPERTIES OBJECT_DEPENDS "${SURFACES}")
target_link_libraries(game PRIVATE common)

add_executable(gridlock src/main.cpp src/platform/window.cpp $<TARGET_OBJECTS:game>)
target_link_libraries(gridlock PRIVATE common)

if(GRIDLOCK_TESTS)
  add_executable(harness tests/harness.cpp $<TARGET_OBJECTS:game>)
  target_link_libraries(harness PRIVATE common)
endif()

# cmake --install build --prefix ~/.local puts the game into the menu of the desktop
install(TARGETS gridlock)
install(FILES assets/icon.png DESTINATION share/icons/hicolor/256x256/apps RENAME gridlock-02.png)
# The entry's command stays as it is if the player has pointed it at a script of his own, e.g. one that limits the graphics card.
install(CODE "
  set(entry \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/share/applications/gridlock-02.desktop\")
  set(own \"\")
  if(EXISTS \"\${entry}\")
    file(STRINGS \"\${entry}\" own REGEX \"^Exec=\" LIMIT_COUNT 1)
  endif()
  configure_file(\"${CMAKE_SOURCE_DIR}/assets/gridlock-02.desktop.in\" \"\${entry}.new\" @ONLY)
  file(READ \"\${entry}.new\" text)
  if(own)
    string(REGEX REPLACE \"Exec=[^\\n]*\" \"\${own}\" text \"\${text}\")
  endif()
  file(WRITE \"\${entry}\" \"\${text}\")
  file(REMOVE \"\${entry}.new\")
  message(STATUS \"Menu entry: \${own}\")")
