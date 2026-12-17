#include "memory/BuddyAllocator.h"

#include <algorithm>
#include <stdexcept>

namespace simulator {

namespace {

bool isPowerOfTwo(int value) {
    return value > 0 && (value & (value - 1)) == 0;
}

}  // namespace

BuddyAllocator::BuddyAllocator(int totalKb, int minBlockKb)
    : totalKb_(totalKb), minBlockKb_(minBlockKb), maxOrder_(0) {
    if (!isPowerOfTwo(totalKb) || !isPowerOfTwo(minBlockKb) || totalKb < minBlockKb) {
        throw std::invalid_argument(
            "BuddyAllocator: la memoria y el bloque minimo deben ser potencias de 2 "
            "y la memoria no puede ser menor que el bloque minimo");
    }
    while (blockSizeKb(maxOrder_) < totalKb_) {
        ++maxOrder_;
    }
    // Al inicio hay un unico bloque libre: toda la memoria, en la direccion 0.
    freeLists_.resize(static_cast<std::size_t>(maxOrder_) + 1);
    freeLists_[static_cast<std::size_t>(maxOrder_)].insert(0);
}

int BuddyAllocator::blockSizeKb(int order) const {
    return minBlockKb_ << order;
}

int BuddyAllocator::orderFor(int sizeKb) const {
    if (sizeKb > totalKb_) {
        return -1;
    }
    int order = 0;
    while (blockSizeKb(order) < sizeKb) {
        ++order;
    }
    return order;
}

bool BuddyAllocator::allocate(int processId, int sizeKb) {
    if (processId == kFreeBlockId || sizeKb <= 0) {
        return false;
    }
    if (allocations_.count(processId) != 0) {
        return false;  // El proceso ya tiene memoria
    }
    const int order = orderFor(sizeKb);
    if (order < 0) {
        return false;
    }

    // 1) Buscar el orden mas pequeno (>= order) que tenga un bloque libre.
    int source = order;
    while (source <= maxOrder_ && freeLists_[static_cast<std::size_t>(source)].empty()) {
        ++source;
    }
    if (source > maxOrder_) {
        return false;  // No hay ningun bloque libre suficientemente grande
    }

    // 2) Tomar el bloque de menor direccion de ese orden.
    auto& sourceList = freeLists_[static_cast<std::size_t>(source)];
    const int start = *sourceList.begin();
    sourceList.erase(sourceList.begin());

    // 3) Partir el bloque por la mitad hasta llegar al orden pedido. Nos quedamos
    //    con la mitad baja y la mitad alta (el buddy) pasa a la lista libre.
    while (source > order) {
        --source;
        freeLists_[static_cast<std::size_t>(source)].insert(start + blockSizeKb(source));
    }

    allocations_[processId] = Allocation{start, order, sizeKb};
    return true;
}

ReleaseResult BuddyAllocator::release(int processId) {
    ReleaseResult result;
    const auto found = allocations_.find(processId);
    if (found == allocations_.end()) {
        return result;
    }
    int start = found->second.start;
    int order = found->second.order;
    allocations_.erase(found);
    result.released = true;

    // Foto "antes de fusionar": el bloque ya esta libre pero todavia no se une con su buddy.
    freeLists_[static_cast<std::size_t>(order)].insert(start);
    result.unmergedSnapshot = snapshot();
    freeLists_[static_cast<std::size_t>(order)].erase(start);

    // Fusionar hacia arriba mientras el buddy este libre y del mismo tamano.
    // La direccion del buddy se obtiene con un XOR: start ^ tamano.
    while (order < maxOrder_) {
        const int buddy = start ^ blockSizeKb(order);
        auto& list = freeLists_[static_cast<std::size_t>(order)];
        const auto buddyIt = list.find(buddy);
        if (buddyIt == list.end()) {
            break;  // El buddy esta ocupado o partido: no se puede fusionar
        }
        list.erase(buddyIt);
        start = std::min(start, buddy);
        ++order;
        ++result.merges;
    }
    freeLists_[static_cast<std::size_t>(order)].insert(start);
    return result;
}

std::vector<MemoryBlock> BuddyAllocator::snapshot() const {
    std::vector<MemoryBlock> blocks;
    for (int order = 0; order <= maxOrder_; ++order) {
        for (int start : freeLists_[static_cast<std::size_t>(order)]) {
            blocks.push_back(MemoryBlock{start, blockSizeKb(order), kFreeBlockId, 0});
        }
    }
    for (const auto& entry : allocations_) {
        const Allocation& a = entry.second;
        blocks.push_back(MemoryBlock{a.start, blockSizeKb(a.order), entry.first, a.requestedKb});
    }
    std::sort(blocks.begin(), blocks.end(),
              [](const MemoryBlock& x, const MemoryBlock& y) { return x.start < y.start; });
    return blocks;
}

int BuddyAllocator::totalKb() const {
    return totalKb_;
}

int BuddyAllocator::minBlockKb() const {
    return minBlockKb_;
}

std::string BuddyAllocator::name() const {
    return "Buddy System";
}

}  // namespace simulator
