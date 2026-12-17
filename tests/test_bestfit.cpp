// Pruebas de Mejor Ajuste (Best Fit).
#include <random>
#include <vector>

#include "MemoryInvariants.h"
#include "TestSupport.h"
#include "memory/BestFitAllocator.h"

using namespace simulator;
using namespace invariants;

namespace {

// Comprueba todas las propiedades que debe cumplir la memoria de Mejor Ajuste.
bool memoryIsConsistent(const BestFitAllocator& mem) {
    const auto blocks = mem.snapshot();
    return coversMemoryExactly(blocks, mem.totalKb()) && eachProcessAppearsOnce(blocks) &&
           requestsFitInTheirBlocks(blocks) && noAdjacentFreeBlocks(blocks) &&
           freeKb(blocks) + usedKb(blocks) == mem.totalKb();
}

// Estado inicial: un unico hueco con toda la memoria.
void testInitialState() {
    BestFitAllocator mem(1024);
    const auto blocks = mem.snapshot();
    CHECK_EQ(static_cast<int>(blocks.size()), 1);
    CHECK(blocks[0].isFree());
    CHECK_EQ(blocks[0].start, 0);
    CHECK_EQ(blocks[0].size, 1024);
    CHECK(memoryIsConsistent(mem));
}

// Asignar un proceso en memoria vacia: queda al inicio y el resto es un hueco.
void testAllocateInEmptyMemory() {
    BestFitAllocator mem(1024);
    CHECK(mem.allocate(1, 300));
    const auto blocks = mem.snapshot();
    CHECK_EQ(static_cast<int>(blocks.size()), 2);
    CHECK_EQ(blocks[0].processId, 1);
    CHECK_EQ(blocks[0].start, 0);
    CHECK_EQ(blocks[0].size, 300);
    CHECK(blocks[1].isFree());
    CHECK_EQ(blocks[1].start, 300);
    CHECK_EQ(blocks[1].size, 724);
    CHECK(memoryIsConsistent(mem));
}

// Con dos huecos posibles (300 y 200), una peticion de 150 debe ir al de 200.
void testChoosesSmallestSuitableHole() {
    BestFitAllocator mem(1024);
    CHECK(mem.allocate(1, 100));  // 0..100
    CHECK(mem.allocate(2, 300));  // 100..400
    CHECK(mem.allocate(3, 100));  // 400..500
    CHECK(mem.allocate(4, 200));  // 500..700
    CHECK(mem.allocate(5, 324));  // 700..1024 (ajuste exacto, sin sobrante)
    CHECK_EQ(freeKb(mem.snapshot()), 0);
    CHECK(!mem.allocate(6, 32));  // Memoria llena

    CHECK(mem.release(2).released);  // Hueco de 300 en 100
    CHECK(mem.release(4).released);  // Hueco de 200 en 500

    CHECK(mem.allocate(6, 150));
    const auto blocks = mem.snapshot();
    const MemoryBlock* p6 = blockOf(blocks, 6);
    CHECK(p6 != nullptr);
    if (p6 != nullptr) {
        CHECK_EQ(p6->start, 500);  // Primer ajuste habria elegido el hueco de 300
        CHECK_EQ(p6->size, 150);
    }
    // El hueco de 300 sigue intacto y el de 200 dejo un sobrante de 50.
    bool hole300 = false;
    bool hole50 = false;
    for (const MemoryBlock& b : blocks) {
        hole300 = hole300 || (b.isFree() && b.start == 100 && b.size == 300);
        hole50 = hole50 || (b.isFree() && b.start == 650 && b.size == 50);
    }
    CHECK(hole300);
    CHECK(hole50);
    CHECK(memoryIsConsistent(mem));
}

// Con dos huecos del mismo tamano gana el de menor direccion.
void testTieGoesToLowestAddress() {
    BestFitAllocator mem(1000);
    CHECK(mem.allocate(1, 200));  // 0..200
    CHECK(mem.allocate(2, 100));  // 200..300
    CHECK(mem.allocate(3, 200));  // 300..500
    CHECK(mem.allocate(4, 100));  // 500..600
    CHECK(mem.allocate(5, 400));  // 600..1000
    mem.release(1);
    mem.release(3);  // Dos huecos de 200 (en 0 y en 300)
    CHECK(mem.allocate(6, 150));
    const auto blocks = mem.snapshot();
    const MemoryBlock* p6 = blockOf(blocks, 6);
    CHECK(p6 != nullptr);
    if (p6 != nullptr) {
        CHECK_EQ(p6->start, 0);
    }
    CHECK(memoryIsConsistent(mem));
}

// Regla de 32 KB: sobrante >= 32 -> se divide; sobrante < 32 -> no se divide.
void testSplitThreshold() {
    {
        BestFitAllocator mem(1000);
        CHECK(mem.allocate(1, 900));  // Hueco restante: 100
        CHECK(mem.allocate(2, 68));   // Sobran exactamente 32: se divide
        const auto blocks = mem.snapshot();
        CHECK_EQ(static_cast<int>(blocks.size()), 3);
        CHECK_EQ(blockOf(blocks, 2)->size, 68);
        CHECK(blocks[2].isFree());
        CHECK_EQ(blocks[2].size, 32);
        CHECK(memoryIsConsistent(mem));
    }
    {
        BestFitAllocator mem(1000);
        CHECK(mem.allocate(1, 900));  // Hueco restante: 100
        CHECK(mem.allocate(2, 69));   // Sobran 31: NO se divide
        const auto blocks = mem.snapshot();
        CHECK_EQ(static_cast<int>(blocks.size()), 2);
        const MemoryBlock* p2 = blockOf(blocks, 2);
        CHECK(p2 != nullptr);
        if (p2 != nullptr) {
            CHECK_EQ(p2->size, 100);         // Se queda con todo el hueco
            CHECK_EQ(p2->requestedKb, 69);   // Pero pidio 69
            CHECK_EQ(p2->internalWasteKb(), 31);
        }
        CHECK_EQ(freeKb(blocks), 0);
        CHECK(memoryIsConsistent(mem));
    }
}

// Liberar fusiona huecos vecinos y cuenta las fusiones.
void testReleaseMergesNeighbours() {
    BestFitAllocator mem(1000);
    CHECK(mem.allocate(1, 100));  // 0..100
    CHECK(mem.allocate(2, 100));  // 100..200
    CHECK(mem.allocate(3, 100));  // 200..300, despues hueco 300..1000

    ReleaseResult r1 = mem.release(1);  // Vecinos: nada libre
    CHECK(r1.released);
    CHECK_EQ(r1.merges, 0);

    ReleaseResult r3 = mem.release(3);  // Se une con el hueco final
    CHECK(r3.released);
    CHECK_EQ(r3.merges, 1);
    {
        const auto blocks = mem.snapshot();
        CHECK_EQ(static_cast<int>(blocks.size()), 3);  // hueco, proceso 2, hueco de 800
        CHECK_EQ(blocks[2].start, 200);
        CHECK_EQ(blocks[2].size, 800);
        CHECK(memoryIsConsistent(mem));
    }

    ReleaseResult r2 = mem.release(2);  // Se une con ambos lados
    CHECK(r2.released);
    CHECK_EQ(r2.merges, 2);
    // Antes de fusionar eran tres huecos seguidos: 100, 100 (el liberado) y 800.
    CHECK_EQ(static_cast<int>(r2.unmergedSnapshot.size()), 3);
    CHECK_EQ(r2.unmergedSnapshot[0].size, 100);
    CHECK_EQ(r2.unmergedSnapshot[1].size, 100);
    CHECK_EQ(r2.unmergedSnapshot[2].size, 800);
    CHECK(freeKb(r2.unmergedSnapshot) == 1000);
    const auto blocks = mem.snapshot();
    CHECK_EQ(static_cast<int>(blocks.size()), 1);
    CHECK(blocks[0].isFree());
    CHECK_EQ(blocks[0].size, 1000);
    CHECK(memoryIsConsistent(mem));
}

// Memoria insuficiente y fragmentacion externa.
void testInsufficientMemory() {
    BestFitAllocator mem(1000);
    CHECK(!mem.allocate(1, 1001));  // Mas grande que toda la memoria
    CHECK_EQ(static_cast<int>(mem.snapshot().size()), 1);

    CHECK(mem.allocate(1, 400));
    CHECK(mem.allocate(2, 200));
    CHECK(mem.allocate(3, 400));
    mem.release(1);
    mem.release(3);  // Dos huecos de 400 separados por el proceso 2
    CHECK_EQ(freeKb(mem.snapshot()), 800);
    CHECK(!mem.allocate(4, 500));  // Hay 800 KB libres, pero ningun hueco de 500
    CHECK(mem.allocate(4, 400));   // Un hueco de 400 si sirve
    CHECK(memoryIsConsistent(mem));
}

// Peticiones invalidas no deben cambiar la memoria.
void testInvalidRequests() {
    BestFitAllocator mem(1000);
    CHECK(!mem.allocate(0, 100));   // El id 0 es de los huecos
    CHECK(!mem.allocate(1, 0));
    CHECK(!mem.allocate(1, -5));
    CHECK_EQ(static_cast<int>(mem.snapshot().size()), 1);

    CHECK(mem.allocate(1, 100));
    CHECK(!mem.allocate(1, 50));    // Proceso duplicado
    CHECK_EQ(static_cast<int>(mem.snapshot().size()), 2);

    CHECK(!mem.release(99).released);  // No existe
    CHECK(!mem.release(0).released);
    CHECK_EQ(static_cast<int>(mem.snapshot().size()), 2);
    CHECK(memoryIsConsistent(mem));
}

// Miles de operaciones al azar (con semilla fija, reproducibles): despues de
// CADA operacion la memoria debe seguir siendo consistente.
void testRandomizedConsistency() {
    BestFitAllocator mem(4096);
    std::mt19937 rng(12345);
    std::vector<int> active;
    int nextId = 1;
    bool consistent = true;

    for (int step = 0; step < 3000 && consistent; ++step) {
        if (active.empty() || rng() % 100 < 55) {
            const int size = static_cast<int>(rng() % 600u) + 1;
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

    // Al liberar todo, la memoria vuelve a ser un solo hueco.
    for (int id : active) {
        mem.release(id);
    }
    const auto blocks = mem.snapshot();
    CHECK_EQ(static_cast<int>(blocks.size()), 1);
    CHECK_EQ(blocks[0].size, 4096);
    CHECK(blocks[0].isFree());
}

}  // namespace

int main() {
    RUN_TEST(testInitialState);
    RUN_TEST(testAllocateInEmptyMemory);
    RUN_TEST(testChoosesSmallestSuitableHole);
    RUN_TEST(testTieGoesToLowestAddress);
    RUN_TEST(testSplitThreshold);
    RUN_TEST(testReleaseMergesNeighbours);
    RUN_TEST(testInsufficientMemory);
    RUN_TEST(testInvalidRequests);
    RUN_TEST(testRandomizedConsistency);
    return testsupport::finish("BestFit");
}
