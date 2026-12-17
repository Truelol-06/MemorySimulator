# Simulador de consola interactivo (un solo archivo). Usa conio.h, por eso es solo para Windows.
add_executable(simulador simulador.cpp)

# Version de verificacion: sin esperas reales y con auto-verificacion de la memoria en cada ciclo.
add_executable(simulador_verificar simulador.cpp)
target_compile_definitions(simulador_verificar PRIVATE SIM_VERIFICAR)
