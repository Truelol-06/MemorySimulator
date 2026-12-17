cmake_minimum_required(VERSION 3.21)
project(MemorySimulator VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_GUI   "Construir la interfaz grafica Qt (opcional)" ON)
option(BUILD_TESTS "Construir las pruebas" ON)

# Opciones de compilador para MSVC: advertencias altas, conformidad estricta, fuentes en UTF-8.
if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
endif()

add_subdirectory(core)      # Logica de la simulacion (sin Qt)
add_subdirectory(console)   # Interfaz de texto (requerida)

if(WIN32)
    add_subdirectory(simulador) # Simulador interactivo de consola (usa conio.h)
endif()

if(BUILD_GUI)
    add_subdirectory(gui)   # Interfaz grafica Qt (opcional)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
