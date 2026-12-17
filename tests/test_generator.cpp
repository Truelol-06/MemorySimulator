// Pruebas del generador de procesos.
#include <stdexcept>
#include <vector>

#include "TestSupport.h"
#include "generation/ProcessGenerator.h"

using namespace simulator;

namespace {

bool generatorThrows(int maxSizeKb, int maxTime) {
    try {
        ProcessGenerator gen(maxSizeKb, maxTime, 1u);
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void testInvalidParameters() {
    CHECK(generatorThrows(0, 10));
    CHECK(generatorThrows(100, 0));
    CHECK(generatorThrows(-1, -1));
    CHECK(!generatorThrows(1, 1));
}

// Ids consecutivos desde 1, valores dentro de los maximos y datos iniciales correctos.
void testGeneratedProcessesAreValid() {
    ProcessGenerator gen(500, 12, 42u);
    bool valid = true;
    for (int i = 1; i <= 5000; ++i) {
        const Process p = gen.next(i * 2);
        valid = valid && p.id == i && p.sizeKb >= 1 && p.sizeKb <= 500 && p.totalTime >= 1 &&
                p.totalTime <= 12 && p.remainingTime == p.totalTime &&
                p.state == ProcessState::Pending && p.arrivalCycle == i * 2 &&
                p.admissionCycle == -1 && p.finishCycle == -1;
    }
    CHECK(valid);
}

// Con muchas muestras se alcanzan los dos extremos del rango.
void testRangeIsFullyCovered() {
    ProcessGenerator gen(8, 10, 7u);
    int minSize = 1000;
    int maxSize = 0;
    int minTime = 1000;
    int maxTime = 0;
    for (int i = 0; i < 10000; ++i) {
        const Process p = gen.next(0);
        minSize = p.sizeKb < minSize ? p.sizeKb : minSize;
        maxSize = p.sizeKb > maxSize ? p.sizeKb : maxSize;
        minTime = p.totalTime < minTime ? p.totalTime : minTime;
        maxTime = p.totalTime > maxTime ? p.totalTime : maxTime;
    }
    CHECK_EQ(minSize, 1);
    CHECK_EQ(maxSize, 8);
    CHECK_EQ(minTime, 1);
    CHECK_EQ(maxTime, 10);
}

// Misma semilla -> misma secuencia; semillas distintas -> secuencias distintas.
void testSeedReproducibility() {
    ProcessGenerator a(1000, 20, 99u);
    ProcessGenerator b(1000, 20, 99u);
    ProcessGenerator c(1000, 20, 100u);
    bool sameSequence = true;
    bool differs = false;
    for (int i = 0; i < 50; ++i) {
        const Process pa = a.next(0);
        const Process pb = b.next(0);
        const Process pc = c.next(0);
        sameSequence = sameSequence && pa.sizeKb == pb.sizeKb && pa.totalTime == pb.totalTime;
        differs = differs || pa.sizeKb != pc.sizeKb || pa.totalTime != pc.totalTime;
    }
    CHECK(sameSequence);
    CHECK(differs);
}

// Maximos de 1: el unico valor posible es 1.
void testMaximumOfOne() {
    ProcessGenerator gen(1, 1, 5u);
    for (int i = 0; i < 20; ++i) {
        const Process p = gen.next(0);
        CHECK_EQ(p.sizeKb, 1);
        CHECK_EQ(p.totalTime, 1);
    }
}

}  // namespace

int main() {
    RUN_TEST(testInvalidParameters);
    RUN_TEST(testGeneratedProcessesAreValid);
    RUN_TEST(testRangeIsFullyCovered);
    RUN_TEST(testSeedReproducibility);
    RUN_TEST(testMaximumOfOne);
    return testsupport::finish("Generator");
}
