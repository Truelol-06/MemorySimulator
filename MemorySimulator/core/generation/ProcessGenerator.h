#pragma once

#include <random>

#include "generation/IProcessSource.h"
#include "models/Process.h"

namespace simulator {

// Genera procesos aleatorios con identificadores consecutivos (1, 2, 3, ...).
// El tamano y el tiempo se eligen al azar entre 1 y el maximo configurado.
// Con la misma semilla se obtiene siempre la misma secuencia (pruebas reproducibles).
class ProcessGenerator : public IProcessSource {
public:
    // maxSizeKb y maxTime deben ser >= 1; si no, lanza std::invalid_argument.
    ProcessGenerator(int maxSizeKb, int maxTime, unsigned seed);

    // Crea el siguiente proceso. Queda Pendiente y con arrivalCycle = currentCycle.
    Process next(int currentCycle) override;

private:
    int maxSizeKb_;
    int maxTime_;
    int nextId_ = 1;
    std::mt19937 rng_;
};

}  // namespace simulator
