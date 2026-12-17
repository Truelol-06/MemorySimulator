// Pruebas de integracion: generador + memoria + Round Robin dentro del Simulator.
#include <cmath>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "MemoryInvariants.h"
#include "TestSupport.h"
#include "simulation/CycleFormatter.h"
#include "simulation/Simulator.h"

using namespace simulator;
using namespace invariants;

namespace {

// Fuente de procesos con una lista fija, para escenarios calculados a mano.
class ScriptedSource : public IProcessSource {
public:
    struct Item {
        int size;
        int time;
    };

    explicit ScriptedSource(std::vector<Item> items) : items_(std::move(items)) {}

    Process next(int) override {
        if (index_ >= items_.size()) {
            throw std::out_of_range("ScriptedSource: se acabaron los procesos");
        }
        Process p;
        p.id = static_cast<int>(index_) + 1;
        p.sizeKb = items_[index_].size;
        p.totalTime = items_[index_].time;
        ++index_;
        return p;
    }

private:
    std::vector<Item> items_;
    std::size_t index_ = 0;
};

std::vector<MemoryBlock> blocksOf(const std::vector<MemoryEntry>& entries) {
    std::vector<MemoryBlock> blocks;
    for (const MemoryEntry& e : entries) {
        blocks.push_back(e.block);
    }
    return blocks;
}

bool near(double a, double b) {
    return std::fabs(a - b) < 1e-6;
}

SimulationConfig makeConfig(int memoryKb, int quantum, MemoryAlgorithm algorithm) {
    SimulationConfig config;
    config.memoryKb = memoryKb;
    config.quantum = quantum;
    config.maxProcessSizeKb = memoryKb;
    config.maxProcessTime = 10;
    config.algorithm = algorithm;
    return config;
}

// Revisa todas las propiedades que deben cumplirse al final de CADA ciclo.
bool simulatorIsConsistent(const Simulator& sim) {
    const SimulationConfig& config = sim.config();
    const std::vector<MemoryEntry> memory = sim.memory();
    const std::vector<MemoryBlock> blocks = blocksOf(memory);

    // Memoria: sin traslapes ni perdidas, procesos una sola vez.
    if (!coversMemoryExactly(blocks, config.memoryKb) || !eachProcessAppearsOnce(blocks) ||
        !requestsFitInTheirBlocks(blocks)) {
        return false;
    }
    if (config.algorithm == MemoryAlgorithm::Buddy) {
        if (!buddyStructureIsValid(blocks, kMinSplitKb)) {
            return false;
        }
    } else if (!noAdjacentFreeBlocks(blocks)) {
        return false;
    }

    // Consistencia memoria <-> cola de Round Robin.
    const std::vector<Process> queue = sim.readyQueue();
    std::set<int> queueIds;
    long long executedByResidents = 0;
    for (const Process& p : queue) {
        if (!queueIds.insert(p.id).second) {
            return false;  // Un proceso dos veces en la cola
        }
        if (p.remainingTime <= 0 || p.remainingTime > p.totalTime) {
            return false;
        }
        executedByResidents += p.totalTime - p.remainingTime;
        const MemoryBlock* block = blockOf(blocks, p.id);
        if (block == nullptr || block->requestedKb != p.sizeKb) {
            return false;  // En la cola pero sin memoria (o con otro tamano)
        }
    }
    std::set<int> residentIds;
    for (const MemoryEntry& e : memory) {
        if (!e.block.isFree()) {
            residentIds.insert(e.block.processId);
        }
    }
    if (residentIds != queueIds) {
        return false;
    }
    for (const MemoryEntry& e : memory) {  // Tiempo restante mostrado = el de la cola
        if (!e.block.isFree()) {
            for (const Process& p : queue) {
                if (p.id == e.block.processId && p.remainingTime != e.remainingTime) {
                    return false;
                }
            }
        }
    }

    // Proceso pendiente: siempre hay uno, y aun no tiene memoria.
    if (sim.pendingQueue().size() != 1 || residentIds.count(sim.pendingQueue().front().id) != 0) {
        return false;
    }

    // Conservacion de procesos y de tiempo de CPU.
    long long executedByFinished = 0;
    for (const Process& p : sim.finishedProcesses()) {
        if (residentIds.count(p.id) != 0 || p.remainingTime != 0) {
            return false;
        }
        executedByFinished += p.totalTime;
    }
    const Statistics stats = sim.statistics();
    if (stats.generatedProcesses != static_cast<int>(sim.finishedProcesses().size()) +
                                        static_cast<int>(queue.size()) + 1) {
        return false;
    }
    return stats.cpuTimeUsed == executedByFinished + executedByResidents;
}

void testInvalidConfigThrows() {
    SimulationConfig config;
    config.quantum = 0;
    bool throwsQuantum = false;
    try {
        Simulator sim(config, 1u);
    } catch (const std::invalid_argument&) {
        throwsQuantum = true;
    }
    CHECK(throwsQuantum);

    config = SimulationConfig();
    config.memoryKb = 2048;
    bool throwsMemory = false;
    try {
        Simulator sim(config, 1u);
    } catch (const std::invalid_argument&) {
        throwsMemory = true;
    }
    CHECK(throwsMemory);
}

void testInitialState() {
    Simulator sim(makeConfig(1024, 2, MemoryAlgorithm::BestFit), 5u);
    CHECK_EQ(sim.cycle(), 0);
    CHECK_EQ(static_cast<int>(sim.pendingQueue().size()), 1);  // Ya hay un proceso listo para entrar
    CHECK(sim.readyQueue().empty());
    CHECK_EQ(formatMemory(sim.memory()), "[0,1024,0]");
    CHECK(simulatorIsConsistent(sim));
}

// Escenario de Mejor Ajuste calculado a mano (memoria 1024 KB, cuanto 2).
void testScriptedBestFitScenario() {
    SimulationConfig config = makeConfig(1024, 2, MemoryAlgorithm::BestFit);
    Simulator sim(config, std::make_unique<ScriptedSource>(std::vector<ScriptedSource::Item>{
                              {300, 4}, {200, 2}, {500, 6}, {600, 3}, {100, 1}, {100, 100},
                              {100, 100}, {100, 100}, {100, 100}, {100, 100}}));

    std::vector<CycleReport> r;
    for (int i = 0; i < 8; ++i) {
        r.push_back(sim.step());
        CHECK(simulatorIsConsistent(sim));
    }

    // Memoria al final de cada ciclo.
    CHECK_EQ(formatMemory(r[0].memoryFinal), "[1,300,2] [0,724,0]");
    CHECK_EQ(formatMemory(r[1].memoryFinal), "[0,300,0] [2,200,2] [0,524,0]");
    CHECK_EQ(formatMemory(r[2].memoryFinal), "[0,500,0] [3,524,6]");  // 524: sobraban 24 < 32, no se divide
    CHECK_EQ(formatMemory(r[3].memoryFinal), "[0,500,0] [3,524,4]");
    CHECK_EQ(formatMemory(r[4].memoryFinal), "[0,500,0] [3,524,2]");
    CHECK_EQ(formatMemory(r[5].memoryFinal), "[0,1024,0]");
    CHECK_EQ(formatMemory(r[6].memoryFinal), "[4,600,1] [0,424,0]");
    CHECK_EQ(formatMemory(r[7].memoryFinal), "[0,600,0] [5,100,1] [0,324,0]");

    // Proceso atendido en cada ciclo.
    const int servedIds[8] = {1, 1, 2, 3, 3, 3, 4, 4};
    for (int i = 0; i < 8; ++i) {
        CHECK_EQ(r[static_cast<std::size_t>(i)].served.id, servedIds[i]);
    }

    // El proceso 4 (600 KB) no cabe en los ciclos 4, 5 y 6 y entra en el 7.
    CHECK(r[3].blocked && r[4].blocked && r[5].blocked);
    CHECK_EQ(r[3].blockedProcess.id, 4);
    CHECK(!r[3].admitted);
    CHECK(r[6].admitted);
    CHECK_EQ(r[6].admittedProcess.id, 4);

    // Terminan los procesos 1, 2, 3 y 4 en los ciclos 2, 3, 6 y 8.
    CHECK(r[1].finished && r[2].finished && r[5].finished && r[7].finished);
    CHECK(!r[0].finished && !r[3].finished && !r[4].finished && !r[6].finished);

    // Fusiones de huecos: ciclo 3 (1 fusion), ciclo 6 (1 fusion), el resto ninguna.
    CHECK_EQ(r[1].merges, 0);
    CHECK_EQ(r[2].merges, 1);
    CHECK_EQ(r[5].merges, 1);
    CHECK_EQ(r[7].merges, 0);
    CHECK_EQ(formatMemory(r[2].memoryAfterUnload), "[0,300,0] [0,200,0] [3,524,6]");
    CHECK_EQ(formatMemory(r[2].memoryAfterMerge), "[0,500,0] [3,524,6]");
    CHECK_EQ(formatMemory(r[5].memoryAfterUnload), "[0,500,0] [0,524,0]");

    // Texto completo de tres ciclos, con el estilo del profesor.
    const std::vector<std::string> cycle1 = {
        "=== Ciclo 1 ===",
        "Entra Proceso [1,300,4]",
        "[1,300,4] [0,724,0]",
        "Atendiendo proceso [1,300,4]",
        "Lista RR [1,300,2]",
        "[1,300,2] [0,724,0]",
        "Proceso listo para entrar: [2,200,2]"};
    CHECK((formatCycle(r[0]) == cycle1));

    const std::vector<std::string> cycle3 = {
        "=== Ciclo 3 ===",
        "Entra Proceso [3,500,6]",
        "[0,300,0] [2,200,2] [3,524,6]",
        "Atendiendo proceso [2,200,2]",
        "Lista RR [3,500,6]",
        "Descargando proceso [2,200,0]",
        "[0,300,0] [0,200,0] [3,524,6]",
        "Condensando huecos",
        "[0,500,0] [3,524,6]",
        "Proceso listo para entrar: [4,600,3]"};
    CHECK((formatCycle(r[2]) == cycle3));

    const std::vector<std::string> cycle4 = {
        "=== Ciclo 4 ===",
        "Proceso [4,600,3] espera: no hay hueco suficiente",
        "Atendiendo proceso [3,500,6]",
        "Lista RR [3,500,4]",
        "[0,500,0] [3,524,4]",
        "Proceso listo para entrar: [4,600,3]"};
    CHECK((formatCycle(r[3]) == cycle4));

    // Estadisticas calculadas a mano.
    const Statistics s = sim.statistics();
    CHECK_EQ(s.cycles, 8);
    CHECK_EQ(s.generatedProcesses, 6);
    CHECK_EQ(s.admittedProcesses, 5);
    CHECK_EQ(s.finishedProcesses, 4);
    CHECK_EQ(s.cpuTimeUsed, 15);
    CHECK_EQ(s.blockedCycles, 3);
    CHECK(near(s.averageTurnaround, 3.25));  // (2 + 2 + 4 + 5) / 4
    CHECK(near(s.averageWait, 1.6));         // (1 + 1 + 1 + 4 + 1) / 5
    CHECK(near(s.averageMemoryOccupancy, 33.837890625));  // 2772 KB-ciclo / (8 * 1024)
    CHECK(near(s.peakMemoryOccupancy, 58.59375));         // 600 / 1024
    CHECK(near(s.averageInternalFragmentationKb, 9.0));   // 24 KB durante 3 ciclos / 8
    CHECK(near(s.averageExternalFragmentationKb, 78.0));  // (300 + 324) / 8
}

// Escenario de Buddy System calculado a mano (memoria 1024 KB, cuanto 2).
void testScriptedBuddyScenario() {
    SimulationConfig config = makeConfig(1024, 2, MemoryAlgorithm::Buddy);
    Simulator sim(config, std::make_unique<ScriptedSource>(std::vector<ScriptedSource::Item>{
                              {100, 4}, {240, 4}, {64, 2}, {30, 2}, {500, 2}, {32, 50},
                              {32, 50}, {32, 50}}));

    std::vector<CycleReport> r;
    for (int i = 0; i < 5; ++i) {
        r.push_back(sim.step());
        CHECK(simulatorIsConsistent(sim));
    }

    // 100 KB -> bloque de 128; el resto se parte en 128 + 256 + 512.
    CHECK_EQ(formatMemory(r[0].memoryFinal), "[1,128,2] [0,128,0] [0,256,0] [0,512,0]");
    CHECK_EQ(formatCycle(r[0])[1], "Entra Proceso [1,100,4]");  // Se muestra lo pedido (100)...
    CHECK_EQ(formatCycle(r[0])[2], "[1,128,4] [0,128,0] [0,256,0] [0,512,0]");  // ...y el bloque (128)

    // Ciclo 2: termina el 1; sus dos mitades de 128 son buddies libres y se fusionan en 256.
    CHECK_EQ(formatMemory(r[1].memoryAfterUnload), "[0,128,0] [0,128,0] [2,256,4] [0,512,0]");
    CHECK_EQ(r[1].merges, 1);
    CHECK_EQ(formatMemory(r[1].memoryFinal), "[0,256,0] [2,256,4] [0,512,0]");

    // Ciclo 3: 64 KB parte el bloque libre de 256 (el mas pequeno que alcanza).
    CHECK_EQ(formatMemory(r[2].memoryFinal), "[3,64,2] [0,64,0] [0,128,0] [2,256,2] [0,512,0]");

    // Ciclo 4: 30 KB -> bloque minimo de 32. Termina el 3, pero su buddy esta partido: no se fusiona.
    CHECK_EQ(formatMemory(r[3].memoryFinal),
             "[0,64,0] [4,32,2] [0,32,0] [0,128,0] [2,256,2] [0,512,0]");
    CHECK(r[3].finished);
    CHECK_EQ(r[3].merges, 0);

    // Ciclo 5: 500 KB -> 512; termina el 2 y tampoco se fusiona (su buddy esta partido).
    CHECK_EQ(formatMemory(r[4].memoryFinal),
             "[0,64,0] [4,32,2] [0,32,0] [0,128,0] [0,256,0] [5,512,2]");
    CHECK_EQ(r[4].merges, 0);

    // Fragmentacion interna: p4 (30 en 32) -> 2; p5 (500 en 512) -> 12.
    const Statistics s = sim.statistics();
    CHECK_EQ(s.finishedProcesses, 3);
}

// Mismos parametros y semilla -> exactamente la misma simulacion.
void testSameSeedSameSimulation() {
    const SimulationConfig config = makeConfig(4096, 3, MemoryAlgorithm::Buddy);
    Simulator a(config, 321u);
    Simulator b(config, 321u);
    Simulator c(config, 322u);
    std::string textA;
    std::string textB;
    std::string textC;
    for (int i = 0; i < 300; ++i) {
        for (const std::string& line : formatCycle(a.step())) {
            textA += line + "\n";
        }
        for (const std::string& line : formatCycle(b.step())) {
            textB += line + "\n";
        }
        for (const std::string& line : formatCycle(c.step())) {
            textC += line + "\n";
        }
    }
    CHECK(textA == textB);
    CHECK(textA != textC);
}

// Largas simulaciones con ambos algoritmos, las tres memorias y varios cuantos:
// despues de CADA ciclo se revisan todas las propiedades.
void testLongRunsStayConsistent() {
    int runs = 0;
    int totalBlockedCycles = 0;
    int totalMerges = 0;
    int totalFinished = 0;
    for (MemoryAlgorithm algorithm : {MemoryAlgorithm::BestFit, MemoryAlgorithm::Buddy}) {
        for (int memoryKb : {1024, 4096, 8192}) {
            for (int quantum : {1, 2, 5}) {
                for (int sizeDivisor : {1, 2, 8}) {  // Procesos de hasta toda la memoria, la mitad o 1/8
                    SimulationConfig config = makeConfig(memoryKb, quantum, algorithm);
                    config.maxProcessSizeKb = memoryKb / sizeDivisor;
                    config.maxProcessTime = 15;
                    Simulator sim(config, 1000u + static_cast<unsigned>(runs));
                    ++runs;
                    bool consistent = true;
                    for (int cycle = 1; cycle <= 600 && consistent; ++cycle) {
                        const CycleReport report = sim.step();
                        consistent = simulatorIsConsistent(sim) && report.cycle == cycle;
                        // Cada foto intermedia tambien cubre toda la memoria.
                        consistent = consistent &&
                                     coversMemoryExactly(blocksOf(report.memoryAfterAdmission), memoryKb) &&
                                     coversMemoryExactly(blocksOf(report.memoryFinal), memoryKb);
                        if (report.finished) {
                            consistent = consistent &&
                                         coversMemoryExactly(blocksOf(report.memoryAfterUnload), memoryKb);
                            // El proceso que termino ya no esta en memoria.
                            const std::vector<MemoryBlock> finalBlocks = blocksOf(report.memoryFinal);
                            consistent = consistent &&
                                         blockOf(finalBlocks, report.finishedProcess.id) == nullptr;
                        }
                        // Si no entro nadie es porque el proceso listo no cupo.
                        consistent = consistent && (report.admitted != report.blocked);
                        totalMerges += report.merges;
                    }
                    CHECK(consistent);
                    const Statistics s = sim.statistics();
                    totalBlockedCycles += s.blockedCycles;
                    totalFinished += s.finishedProcesses;
                    CHECK(s.averageMemoryOccupancy >= 0.0 && s.averageMemoryOccupancy <= 100.0);
                    CHECK(s.averageTurnaround >= s.averageWait || s.finishedProcesses == 0);
                }
            }
        }
    }
    // Se comprueba que las pruebas realmente ejercitaron esas situaciones.
    CHECK(runs == 54);
    CHECK(totalBlockedCycles > 0);  // Hubo procesos esperando memoria
    CHECK(totalMerges > 0);         // Hubo fusiones
    CHECK(totalFinished > 0);
}

}  // namespace

int main() {
    RUN_TEST(testInvalidConfigThrows);
    RUN_TEST(testInitialState);
    RUN_TEST(testScriptedBestFitScenario);
    RUN_TEST(testScriptedBuddyScenario);
    RUN_TEST(testSameSeedSameSimulation);
    RUN_TEST(testLongRunsStayConsistent);
    return testsupport::finish("Simulator");
}
