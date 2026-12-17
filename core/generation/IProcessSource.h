#pragma once

#include "models/Process.h"

namespace simulator {

// De donde salen los procesos. El simulador solo conoce esta interfaz, asi que
// puede usar el generador aleatorio o, en las pruebas, una lista de procesos fija.
class IProcessSource {
public:
    virtual ~IProcessSource() = default;

    // Devuelve el siguiente proceso (id, tamano y tiempo). El simulador completa
    // el resto de sus datos (estado, ciclo de llegada...).
    virtual Process next(int currentCycle) = 0;
};

}  // namespace simulator
