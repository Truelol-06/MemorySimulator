find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(CMAKE_AUTOMOC ON)

qt_add_executable(sim_gui WIN32
    main.cpp
    MainWindow.h
    MainWindow.cpp
    MemoryView.h
    MemoryView.cpp
)

target_link_libraries(sim_gui PRIVATE simcore Qt6::Widgets)

# En Windows, copia junto al .exe las DLL de Qt que necesita (windeployqt),
# para poder ejecutar el programa directamente desde Visual Studio.
if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${Qt6_DIR}/../../../bin")
    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET sim_gui POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations "$<TARGET_FILE:sim_gui>"
            COMMENT "Copiando dependencias de Qt con windeployqt")
    else()
        message(WARNING "No se encontro windeployqt; el .exe no tendra las DLL de Qt.")
    endif()
endif()
