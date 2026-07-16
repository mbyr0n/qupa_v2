cmake_minimum_required(VERSION 3.16)
project(argos3_qupa VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Por defecto, simulador
if(NOT DEFINED ARGOS_BUILD_FOR)
  set(ARGOS_BUILD_FOR simulator)
endif()

# --- ARGoS core ---
find_package(ARGoS REQUIRED CONFIG
  HINTS
    ${ARGOS3_DIR}
    ${CMAKE_INSTALL_PREFIX}/share/argos3/cmake)
include_directories(${ARGOS_INCLUDE_DIRS})
link_directories(${ARGOS_LIBRARY_DIR})

# --- PkgConfig ---
find_package(PkgConfig REQUIRED)

# --- Lua (5.3 o 5.2) ---
pkg_check_modules(LUA53 QUIET IMPORTED_TARGET lua5.3)
pkg_check_modules(LUA52 QUIET IMPORTED_TARGET lua5.2)
if(LUA53_FOUND)
  set(LUA_INCLUDE_DIRS ${LUA53_INCLUDE_DIRS})
  set(LUA_LIBRARIES PkgConfig::LUA53)
elseif(LUA52_FOUND)
  message(WARNING "Lua 5.3 no encontrada, usando Lua 5.2")
  set(LUA_INCLUDE_DIRS ${LUA52_INCLUDE_DIRS})
  set(LUA_LIBRARIES PkgConfig::LUA52)
else()
  message(FATAL_ERROR "No se encontró Lua (instala liblua5.3-dev o liblua5.2-dev).")
endif()
include_directories(${LUA_INCLUDE_DIRS})

# --- Detecta ARGoS Qt-OpenGL por headers (no siempre hay .pc) ---
find_path(ARGOS_QTOPENGL_INCLUDE_DIR
  NAMES argos3/plugins/simulator/visualizations/qt-opengl/qtopengl_widget.h
  PATHS ${ARGOS_INCLUDE_DIRS}
)
if(ARGOS_QTOPENGL_INCLUDE_DIR)
  message(STATUS "Found ARGoS Qt-OpenGL headers: ${ARGOS_QTOPENGL_INCLUDE_DIR}")
  set(HAVE_ARGOS_QTOPENGL TRUE)
  set(CMAKE_AUTOMOC ON)
  find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets OpenGL)
  include_directories(${ARGOS_QTOPENGL_INCLUDE_DIR})
else()
  message(WARNING "ARGoS Qt-OpenGL headers NO encontrados: el QUPA no se dibujará en la GUI")
endif()

add_subdirectory(plugins)
