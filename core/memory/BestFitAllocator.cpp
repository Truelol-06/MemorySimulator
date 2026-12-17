#include "memory/BestFitAllocator.h"

#include <algorithm>
#include <iterator>
#include <stdexcept>

namespace simulator {

BestFitAllocator::BestFitAllocator(int totalKb, int minSplitKb)
    : totalKb_(totalKb), minSplitKb_(std::max(1, minSplitKb)) {
    if (totalKb <= 0) {
        throw std::invalid_argument("BestFitAllocator: la memoria total debe ser mayor que 0");
    }
    // Al inicio hay un unico hueco que ocupa toda la memoria: [0, total, 0].
    blocks_.push_back(MemoryBlock{0, totalKb_, kFreeBlockId, 0});
}

bool BestFitAllocator::allocate(int processId, int sizeKb) {
    if (processId == kFreeBlockId || sizeKb <= 0) {
        return false;
    }
    // Un proceso no puede tener dos bloques.
    const bool alreadyAllocated =
        std::any_of(blocks_.begin(), blocks_.end(),
                    [processId](const MemoryBlock& b) { return b.processId == processId; });
    if (alreadyAllocated) {
        return false;
    }

    // 1) Buscar el hueco mas pequeno donde quepa. Con "<" estricto, ante un empate
    //    se conserva el primero encontrado, es decir, el de menor direccion.
    auto best = blocks_.end();
    for (auto it = blocks_.begin(); it != blocks_.end(); ++it) {
        if (!it->isFree() || it->size < sizeKb) {
            continue;
        }
        if (best == blocks_.end() || it->size < best->size) {
            best = it;
        }
    }
    if (best == blocks_.end()) {
        return false;  // Memoria insuficiente (o demasiado fragmentada)
    }

    // 2) Ocuparlo. Se divide solo si el sobrante alcanza el tamano minimo de split.
    const int leftover = best->size - sizeKb;
    best->processId = processId;
    best->requestedKb = sizeKb;
    if (leftover >= minSplitKb_) {
        const MemoryBlock hole{best->start + sizeKb, leftover, kFreeBlockId, 0};
        best->size = sizeKb;
        blocks_.insert(std::next(best), hole);
    }
    return true;
}

ReleaseResult BestFitAllocator::release(int processId) {
    ReleaseResult result;
    if (processId == kFreeBlockId) {
        return result;
    }
    auto it = std::find_if(blocks_.begin(), blocks_.end(),
                           [processId](const MemoryBlock& b) { return b.processId == processId; });
    if (it == blocks_.end()) {
        return result;
    }

    // 1) Convertir el bloque en hueco.
    it->processId = kFreeBlockId;
    it->requestedKb = 0;
    result.released = true;
    result.unmergedSnapshot = blocks_;  // El hueco ya existe, pero aun no se une con sus vecinos

    // 2) Fusionar con el hueco siguiente, si existe y esta libre.
    auto next = std::next(it);
    if (next != blocks_.end() && next->isFree()) {
        it->size += next->size;
        blocks_.erase(next);
        ++result.merges;
    }

    // 3) Fusionar con el hueco anterior, si existe y esta libre.
    if (it != blocks_.begin()) {
        auto prev = std::prev(it);
        if (prev->isFree()) {
            prev->size += it->size;
            blocks_.erase(it);
            ++result.merges;
        }
    }
    return result;
}

std::vector<MemoryBlock> BestFitAllocator::snapshot() const {
    return blocks_;
}

int BestFitAllocator::totalKb() const {
    return totalKb_;
}

std::string BestFitAllocator::name() const {
    return "Mejor Ajuste";
}

}  // namespace simulator
