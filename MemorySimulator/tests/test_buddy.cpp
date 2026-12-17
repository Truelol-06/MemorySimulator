// Pruebas de Buddy System.
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "MemoryInvariants.h"
#include "TestSupport.h"
#include "memory/BuddyAllocator.h"

using namespace simulator;
using namespace invariants;

namespace {

// Propiedades que debe cumplir la memoria despues de CUALQUIER operacion.
bool memoryIsConsistent(const BuddyAllocator& mem) {
    const auto blocks = mem.snapshot();
    return coversMemoryExactly(blocks, mem.totalKb()) && eachProcessAppearsOnce(blocks) &&
           requestsFitInTheirBlocks(blocks) && buddyStructureIsValid(blocks, mem.minBlockKb()) &&
           freeKb(blocks) + usedKb(blocks) == mem.totalKb();
}

// Resume la memoria en texto: "1:128 F:128 F:256" = proceso 1 con bloque de 128,
// y dos bloques libres (F) de 128 y 256, en orden de direccion.
std::string layoutOf(const std::vector<MemoryBlock>& blocks) {
    std::string text;
    for (const MemoryBlock& b : blocks) {
        if (!text.empty()) {
            text += ' ';
        }
        text += b.isFree() ? std::string("F") : std::to_string(b.processId);
        text += ":" + std::to_string(b.size);
    }
    return text;
}

std::string layout(const BuddyAllocator& mem) {
    return layoutOf(mem.snapshot());
}

bool constructorThrows(int totalKb, int minBlockKb) {
    try {
        BuddyAllocator mem(totalKb, minBlockKb);
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void testInitialStateAndValidation() {
    // Los tres tamanos exigidos: 1, 4 y 8 MB.
    for (int total : {1024, 4096, 8192}) {
        BuddyAllocator mem(total);
        const auto blocks = mem.snapshot();
        CHECK_EQ(static_cast<int>(blocks.size()), 1);
        CHECK(blocks[0].isFree());
        CHECK_EQ(blocks[0].size, total);
        CHECK(memoryIsConsistent(mem));
    }
    CHECK(constructorThrows(1000, 32));  // No es potencia de 2
    CHECK(constructorThrows(0, 32));
    CHECK(constructorThrows(16, 32));    // Menor que el bloque minimo
    CHECK(constructorThrows(1024, 48));  // Bloque minimo que no es potencia de 2
    CHECK(!constructorThrows(32, 32));
}

// Ejemplo oficial de la diapositiva "Example of Buddy System" (1 MB), paso por paso.
void testOfficialExample() {
    BuddyAllocator mem(1024);
    CHECK_EQ(layout(mem), "F:1024");

    CHECK(mem.allocate(1, 100));  // A: pide 100K -> bloque de 128K
    CHECK_EQ(layout(mem), "1:128 F:128 F:256 F:512");

    CHECK(mem.allocate(2, 240));  // B: 240K -> 256K
    CHECK_EQ(layout(mem), "1:128 F:128 2:256 F:512");

    CHECK(mem.allocate(3, 64));   // C: 64K (parte el bloque libre de 128K)
    CHECK_EQ(layout(mem), "1:128 3:64 F:64 2:256 F:512");

    CHECK(mem.allocate(4, 256));  // D: 256K (parte el de 512K)
    CHECK_EQ(layout(mem), "1:128 3:64 F:64 2:256 4:256 F:256");

    ReleaseResult releaseB = mem.release(2);  // Su buddy (0..256) esta partido: no fusiona
    CHECK(releaseB.released);
    CHECK_EQ(releaseB.merges, 0);
    CHECK_EQ(layout(mem), "1:128 3:64 F:64 F:256 4:256 F:256");

    ReleaseResult releaseA = mem.release(1);  // Su buddy (128..256) esta partido: no fusiona
    CHECK_EQ(releaseA.merges, 0);
    CHECK_EQ(layout(mem), "F:128 3:64 F:64 F:256 4:256 F:256");

    CHECK(mem.allocate(5, 75));   // E: 75K -> 128K, ocupa el hueco libre de 128K
    CHECK_EQ(layout(mem), "5:128 3:64 F:64 F:256 4:256 F:256");

    ReleaseResult releaseC = mem.release(3);  // Los dos de 64K se fusionan en uno de 128K
    CHECK_EQ(releaseC.merges, 1);
    CHECK_EQ(layoutOf(releaseC.unmergedSnapshot), "5:128 F:64 F:64 F:256 4:256 F:256");
    CHECK_EQ(layout(mem), "5:128 F:128 F:256 4:256 F:256");

    ReleaseResult releaseE = mem.release(5);  // Fusion en cascada: 128 -> 256 -> 512
    CHECK_EQ(releaseE.merges, 2);
    CHECK_EQ(layoutOf(releaseE.unmergedSnapshot), "F:128 F:128 F:256 4:256 F:256");
    CHECK_EQ(layout(mem), "F:512 4:256 F:256");

    ReleaseResult releaseD = mem.release(4);  // Cascada completa: 256 -> 512 -> 1024
    CHECK_EQ(releaseD.merges, 2);
    CHECK_EQ(layoutOf(releaseD.unmergedSnapshot), "F:512 F:256 F:256");
    CHECK_EQ(layout(mem), "F:1024");
    CHECK(memoryIsConsistent(mem));
}

// Cada peticion se redondea a potencia de 2; la diferencia es fragmentacion interna.
void testInternalFragmentationAndRounding() {
    BuddyAllocator mem(1024);
    CHECK(mem.allocate(1, 100));
    CHECK(mem.allocate(2, 75));
    const auto blocks = mem.snapshot();
    CHECK_EQ(blockOf(blocks, 1)->size, 128);
    CHECK_EQ(blockOf(blocks, 1)->requestedKb, 100);
    CHECK_EQ(blockOf(blocks, 1)->internalWasteKb(), 28);
    CHECK_EQ(blockOf(blocks, 2)->size, 128);
    CHECK_EQ(blockOf(blocks, 2)->internalWasteKb(), 53);
    CHECK_EQ(internalWasteKb(blocks), 81);
    CHECK(memoryIsConsistent(mem));

    // Peticiones pequenas: el minimo es de 32 KB.
    BuddyAllocator small(1024);
    CHECK(small.allocate(1, 1));
    CHECK(small.allocate(2, 32));
    CHECK(small.allocate(3, 33));
    const auto smallBlocks = small.snapshot();
    CHECK_EQ(blockOf(smallBlocks, 1)->size, 32);
    CHECK_EQ(blockOf(smallBlocks, 2)->size, 32);
    CHECK_EQ(blockOf(smallBlocks, 3)->size, 64);
    CHECK(memoryIsConsistent(small));
}

// Peticion del tamano exacto de toda la memoria y mayor que ella.
void testWholeMemoryAndTooBig() {
    BuddyAllocator mem(1024);
    CHECK(!mem.allocate(1, 1025));  // No cabe nunca
    CHECK_EQ(layout(mem), "F:1024");
    CHECK(mem.allocate(1, 1024));   // Ocupa todo
    CHECK_EQ(layout(mem), "1:1024");
    CHECK(!mem.allocate(2, 32));    // Ya no hay nada libre
    CHECK(mem.release(1).released);
    CHECK_EQ(layout(mem), "F:1024");
}

// Llenar la memoria con bloques minimos y liberar en desorden: todo se recupera.
void testFillAndReleaseInAnyOrder() {
    BuddyAllocator mem(1024);
    for (int id = 1; id <= 32; ++id) {  // 32 bloques de 32 KB llenan 1024 KB
        CHECK(mem.allocate(id, 32));
    }
    CHECK_EQ(freeKb(mem.snapshot()), 0);
    CHECK(!mem.allocate(33, 32));       // Memoria insuficiente
    CHECK(memoryIsConsistent(mem));

    // Liberar primero los pares y luego los impares (cada liberacion de los
    // impares completa un par de buddies y dispara fusiones).
    for (int id = 2; id <= 32; id += 2) {
        CHECK(mem.release(id).released);
        CHECK(memoryIsConsistent(mem));
    }
    for (int id = 1; id <= 31; id += 2) {
        CHECK(mem.release(id).released);
        CHECK(memoryIsConsistent(mem));
    }
    CHECK_EQ(layout(mem), "F:1024");
}

// Dos bloques libres que NO son buddies entre si no se fusionan.
void testNonBuddiesAreNotMerged() {
    BuddyAllocator mem(256);
    CHECK(mem.allocate(1, 64));  // 0..64
    CHECK(mem.allocate(2, 64));  // 64..128
    CHECK(mem.allocate(3, 64));  // 128..192
    CHECK(mem.allocate(4, 64));  // 192..256
    mem.release(2);              // Libre 64..128 (su buddy es el proceso 1)
    mem.release(3);              // Libre 128..192 (su buddy es el proceso 4)
    // 64..128 y 128..192 son contiguos y libres, pero no son buddies: no se unen.
    CHECK_EQ(layout(mem), "1:64 F:64 F:64 4:64");
    CHECK(memoryIsConsistent(mem));
    CHECK(!mem.allocate(5, 128));  // 128 KB libres en total, pero ningun bloque de 128
}

void testInvalidRequests() {
    BuddyAllocator mem(1024);
    CHECK(!mem.allocate(0, 100));
    CHECK(!mem.allocate(1, 0));
    CHECK(!mem.allocate(1, -5));
    CHECK_EQ(layout(mem), "F:1024");

    CHECK(mem.allocate(1, 100));
    const std::string before = layout(mem);
    CHECK(!mem.allocate(1, 50));       // Proceso duplicado
    CHECK(!mem.release(99).released);  // No existe
    CHECK(!mem.release(0).released);
    CHECK_EQ(layout(mem), before);
    CHECK(mem.release(1).released);
    CHECK(!mem.release(1).released);   // Doble liberacion
    CHECK(memoryIsConsistent(mem));
}

// Miles de operaciones al azar con semilla fija: la estructura debe ser valida despues de cada una.
void testRandomizedConsistency() {
    for (int total : {1024, 4096, 8192}) {
        BuddyAllocator mem(total);
        std::mt19937 rng(2024u + static_cast<unsigned>(total));
        std::vector<int> active;
        int nextId = 1;
        bool consistent = true;

        for (int step = 0; step < 3000 && consistent; ++step) {
            if (active.empty() || rng() % 100 < 55) {
                const int size = static_cast<int>(rng() % 700u) + 1;
                if (mem.allocate(nextId, size)) {
                    active.push_back(nextId);
                }
                ++nextId;
            } else {
                const std::size_t index = rng() % active.size();
                CHECK(mem.release(active[index]).released);
                active.erase(active.begin() + static_cast<std::ptrdiff_t>(index));
            }
            consistent = memoryIsConsistent(mem);
        }
        CHECK(consistent);

        for (int id : active) {
            mem.release(id);
        }
        CHECK_EQ(static_cast<int>(mem.snapshot().size()), 1);  // Todo se fusiona de nuevo
        CHECK_EQ(mem.snapshot()[0].size, total);
    }
}

}  // namespace

int main() {
    RUN_TEST(testInitialStateAndValidation);
    RUN_TEST(testOfficialExample);
    RUN_TEST(testInternalFragmentationAndRounding);
    RUN_TEST(testWholeMemoryAndTooBig);
    RUN_TEST(testFillAndReleaseInAnyOrder);
    RUN_TEST(testNonBuddiesAreNotMerged);
    RUN_TEST(testInvalidRequests);
    RUN_TEST(testRandomizedConsistency);
    return testsupport::finish("Buddy");
}
