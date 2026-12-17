#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

#include "memory/IMemoryAllocator.h"

namespace simulator {

// Buddy System: la memoria se maneja en bloques cuyo tamano es una potencia de 2.
//   - Una peticion se redondea hacia arriba a la siguiente potencia de 2
//     (con un minimo de minBlockKb). Lo que sobra es fragmentacion interna.
//   - Si no hay un bloque libre de ese tamano, se toma el libre mas pequeno que
//     alcance y se parte por la mitad (cada mitad es "buddy" de la otra) hasta
//     llegar al tamano necesario.
//   - Al liberar, si el buddy tambien esta libre se fusionan y se repite hacia arriba.
//
// Orden k = bloques de tamano (minBlockKb << k). El orden 0 es el bloque minimo
// y el orden maximo es la memoria completa.
class BuddyAllocator : public IMemoryAllocator {
public:
    // totalKb y minBlockKb deben ser potencias de 2 y totalKb >= minBlockKb;
    // si no, lanza std::invalid_argument.
    explicit BuddyAllocator(int totalKb, int minBlockKb = kMinSplitKb);

    bool allocate(int processId, int sizeKb) override;
    ReleaseResult release(int processId) override;
    std::vector<MemoryBlock> snapshot() const override;
    int totalKb() const override;
    std::string name() const override;

    int minBlockKb() const;

private:
    struct Allocation {
        int start;        // Direccion inicial del bloque
        int order;        // Orden del bloque (define su tamano)
        int requestedKb;  // Lo que pidio el proceso
    };

    int blockSizeKb(int order) const;
    int orderFor(int sizeKb) const;  // -1 si la peticion es mayor que toda la memoria

    int totalKb_;
    int minBlockKb_;
    int maxOrder_;

    // freeLists_[k] = direcciones de los bloques libres de orden k (ordenadas, asi
    // siempre se elige el de menor direccion).
    std::vector<std::set<int>> freeLists_;

    // Bloques ocupados, por id de proceso.
    std::map<int, Allocation> allocations_;
};

}  // namespace simulator
