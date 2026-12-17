#pragma once

namespace simulator {

// El profesor representa los huecos libres como [0, tamano, 0]: el Id 0 significa "libre".
constexpr int kFreeBlockId = 0;

// Tamano minimo de division (split) exigido por el requerimiento: 32 KB.
constexpr int kMinSplitKb = 32;

// Un bloque contiguo de memoria. Todas las medidas estan en KB.
struct MemoryBlock {
    int start = 0;                  // Direccion inicial
    int size = 0;                   // Tamano real del bloque
    int processId = kFreeBlockId;   // Proceso que lo ocupa, o 0 si esta libre
    int requestedKb = 0;            // Lo que pidio el proceso (0 si esta libre)

    bool isFree() const { return processId == kFreeBlockId; }

    // Memoria desperdiciada dentro del bloque ocupado (fragmentacion interna).
    int internalWasteKb() const { return isFree() ? 0 : size - requestedKb; }
};

}  // namespace simulator
