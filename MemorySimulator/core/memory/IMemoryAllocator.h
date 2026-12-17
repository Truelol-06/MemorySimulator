#pragma once

#include <string>
#include <vector>

#include "models/MemoryBlock.h"

namespace simulator {

// Resultado de liberar la memoria de un proceso.
struct ReleaseResult {
    bool released = false;  // false si el proceso no tenia memoria asignada
    int merges = 0;         // Cuantas fusiones de huecos hubo ("Condensando huecos")

    // Foto de la memoria justo despues de descargar el proceso y ANTES de fusionar
    // huecos. Sirve para mostrar "Descargando proceso" y luego "Condensando huecos".
    std::vector<MemoryBlock> unmergedSnapshot;
};

// Contrato comun de los algoritmos de colocacion. El simulador solo conoce esta
// interfaz, asi que Mejor Ajuste y Buddy System son intercambiables.
class IMemoryAllocator {
public:
    virtual ~IMemoryAllocator() = default;

    // Intenta colocar un proceso. Devuelve false si no hay espacio o la peticion
    // es invalida (tamano <= 0, id 0 o proceso que ya tiene memoria).
    virtual bool allocate(int processId, int sizeKb) = 0;

    // Libera la memoria del proceso y fusiona los huecos que correspondan.
    virtual ReleaseResult release(int processId) = 0;

    // Foto de la memoria: bloques ordenados por direccion que cubren toda la memoria.
    virtual std::vector<MemoryBlock> snapshot() const = 0;

    virtual int totalKb() const = 0;
    virtual std::string name() const = 0;
};

}  // namespace simulator
