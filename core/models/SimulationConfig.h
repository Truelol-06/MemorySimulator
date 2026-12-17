#pragma once

#include <array>
#include <string>

namespace simulator {

// Algoritmo de colocacion de memoria asignado al Equipo 2.
enum class MemoryAlgorithm {
    BestFit,  // Mejor Ajuste
    Buddy     // Buddy System
};

// Tamanos de memoria permitidos por el requerimiento: 1, 4 u 8 MB (en KB).
inline constexpr std::array<int, 3> kAllowedMemorySizesKb = {1024, 4096, 8192};

// Parametros configurables de la simulacion (modulo de configuracion).
struct SimulationConfig {
    int memoryKb = 4096;               // Tamano total de la memoria (fijo: 1, 4 u 8 MB)
    int quantum = 2;                   // Cuanto del sistema: tiempo por turno de Round Robin
    int maxProcessSizeKb = 1024;       // Tamano maximo de memoria de un proceso
    int maxProcessTime = 10;           // Maximo del cuanto total que puede necesitar un proceso
    MemoryAlgorithm algorithm = MemoryAlgorithm::BestFit;
};

// Revisa la configuracion. Devuelve "" si es valida o el texto del primer error.
inline std::string validateConfig(const SimulationConfig& config) {
    bool memoryAllowed = false;
    for (int allowed : kAllowedMemorySizesKb) {
        memoryAllowed = memoryAllowed || (config.memoryKb == allowed);
    }
    if (!memoryAllowed) {
        return "La memoria debe ser de 1, 4 u 8 MB (1024, 4096 u 8192 KB).";
    }
    if (config.quantum < 1) {
        return "El cuanto del sistema debe ser de al menos 1.";
    }
    if (config.maxProcessSizeKb < 1) {
        return "El tamano maximo de proceso debe ser de al menos 1 KB.";
    }
    if (config.maxProcessSizeKb > config.memoryKb) {
        return "El tamano maximo de proceso no puede superar la memoria total.";
    }
    if (config.maxProcessTime < 1) {
        return "El cuanto maximo por proceso debe ser de al menos 1.";
    }
    return "";
}

}  // namespace simulator
