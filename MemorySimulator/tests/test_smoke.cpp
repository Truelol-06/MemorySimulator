// Prueba minima: comprueba que el ejecutable de pruebas compila, enlaza con
// simcore y que CTest lo ejecuta. Las pruebas reales llegan en la Etapa 7.
#include <iostream>

#include "Version.h"

int main() {
    if (simulator::appTitle().empty() || simulator::appVersion().empty()) {
        std::cerr << "FALLO: titulo o version vacios\n";
        return 1;
    }
    std::cout << "OK: prueba de humo superada\n";
    return 0;
}
