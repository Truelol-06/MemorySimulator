#pragma once

#include <string>
#include <vector>

#include "memory/IMemoryAllocator.h"

namespace simulator {

// Mejor Ajuste (Best Fit): de todos los huecos donde cabe el proceso, elige el
// MAS PEQUENO. Si hay empate, el de menor direccion.
//
// La memoria es una lista de bloques ordenada por direccion. Cada bloque esta
// libre u ocupado, y juntos cubren toda la memoria sin traslapes.
class BestFitAllocator : public IMemoryAllocator {
public:
    // minSplitKb: si al colocar un proceso sobraria menos que esto, no se divide
    // el hueco y el proceso se queda con todo el bloque (fragmentacion interna).
    explicit BestFitAllocator(int totalKb, int minSplitKb = kMinSplitKb);

    bool allocate(int processId, int sizeKb) override;
    ReleaseResult release(int processId) override;
    std::vector<MemoryBlock> snapshot() const override;
    int totalKb() const override;
    std::string name() const override;

private:
    int totalKb_;
    int minSplitKb_;
    std::vector<MemoryBlock> blocks_;  // Ordenados por direccion
};

}  // namespace simulator
