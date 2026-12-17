#pragma once

// Propiedades que SIEMPRE deben cumplirse en la memoria, sin importar el algoritmo.

#include <set>
#include <utility>
#include <vector>

#include "models/MemoryBlock.h"

namespace invariants {

using simulator::MemoryBlock;

// Los bloques empiezan en 0, son contiguos, no se traslapan, ninguno esta vacio
// y juntos suman exactamente la memoria total (no se pierde ni se inventa memoria).
inline bool coversMemoryExactly(const std::vector<MemoryBlock>& blocks, int totalKb) {
    if (blocks.empty() || blocks.front().start != 0) {
        return false;
    }
    int expectedStart = 0;
    for (const MemoryBlock& b : blocks) {
        if (b.size <= 0 || b.start != expectedStart) {
            return false;
        }
        expectedStart += b.size;
    }
    return expectedStart == totalKb;
}

// Ningun proceso aparece en dos bloques.
inline bool eachProcessAppearsOnce(const std::vector<MemoryBlock>& blocks) {
    std::set<int> seen;
    for (const MemoryBlock& b : blocks) {
        if (!b.isFree() && !seen.insert(b.processId).second) {
            return false;
        }
    }
    return true;
}

// Libre => requestedKb 0. Ocupado => 0 < requestedKb <= size.
inline bool requestsFitInTheirBlocks(const std::vector<MemoryBlock>& blocks) {
    for (const MemoryBlock& b : blocks) {
        if (b.isFree() ? b.requestedKb != 0 : (b.requestedKb <= 0 || b.requestedKb > b.size)) {
            return false;
        }
    }
    return true;
}

// Solo para listas de bloques (Mejor Ajuste): nunca hay dos huecos seguidos.
inline bool noAdjacentFreeBlocks(const std::vector<MemoryBlock>& blocks) {
    for (std::size_t i = 1; i < blocks.size(); ++i) {
        if (blocks[i].isFree() && blocks[i - 1].isFree()) {
            return false;
        }
    }
    return true;
}

inline int freeKb(const std::vector<MemoryBlock>& blocks) {
    int total = 0;
    for (const MemoryBlock& b : blocks) {
        if (b.isFree()) {
            total += b.size;
        }
    }
    return total;
}

inline int usedKb(const std::vector<MemoryBlock>& blocks) {
    int total = 0;
    for (const MemoryBlock& b : blocks) {
        if (!b.isFree()) {
            total += b.size;
        }
    }
    return total;
}

// Busca el bloque de un proceso; nullptr si no tiene.
inline const MemoryBlock* blockOf(const std::vector<MemoryBlock>& blocks, int processId) {
    for (const MemoryBlock& b : blocks) {
        if (b.processId == processId) {
            return &b;
        }
    }
    return nullptr;
}

// Solo para Buddy System:
//  - cada bloque mide una potencia de 2 (no menor que el minimo),
//  - esta alineado (su direccion es multiplo de su tamano),
//  - nunca hay dos buddies libres sin fusionar.
inline bool buddyStructureIsValid(const std::vector<MemoryBlock>& blocks, int minBlockKb) {
    std::set<std::pair<int, int>> freeBlocks;  // (direccion, tamano)
    for (const MemoryBlock& b : blocks) {
        if (b.size < minBlockKb || (b.size & (b.size - 1)) != 0) {
            return false;
        }
        if (b.start % b.size != 0) {
            return false;
        }
        if (b.isFree()) {
            freeBlocks.insert(std::make_pair(b.start, b.size));
        }
    }
    for (const auto& fb : freeBlocks) {
        const int buddyStart = fb.first ^ fb.second;
        if (freeBlocks.count(std::make_pair(buddyStart, fb.second)) != 0) {
            return false;
        }
    }
    return true;
}

// Suma de la fragmentacion interna de todos los bloques ocupados.
inline int internalWasteKb(const std::vector<MemoryBlock>& blocks) {
    int total = 0;
    for (const MemoryBlock& b : blocks) {
        total += b.internalWasteKb();
    }
    return total;
}

// Prohibido pasar una lista temporal: el puntero devuelto apuntaria a memoria ya destruida.
const MemoryBlock* blockOf(std::vector<MemoryBlock>&&, int) = delete;

}  // namespace invariants
