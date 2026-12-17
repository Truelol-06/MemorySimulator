#pragma once

#include <deque>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "generation/IProcessSource.h"
#include "memory/IMemoryAllocator.h"
#include "models/Process.h"
#include "models/SimulationConfig.h"
#include "scheduler/RoundRobinScheduler.h"
#include "simulation/CycleReport.h"
#include "simulation/Statistics.h"

namespace simulator {

// Une los tres modulos: generador de procesos + algoritmo de memoria + Round Robin.
//
// Cada llamada a step() es UN ciclo:
//   1. Se intenta meter a memoria el proceso listo para entrar (a lo mucho uno por ciclo).
//      Si no cabe, espera; mientras espera no se genera otro.
//   2. Round Robin atiende al primero de la cola durante un cuanto.
//   3. Si el proceso termino, se descarga: libera su memoria y se fusionan los huecos.
//   4. Si no hay proceso esperando, se genera otro (siempre hay uno listo para entrar).
//
// El simulador no se detiene solo: el usuario decide cuando termina.
class Simulator {
public:
    // Lanza std::invalid_argument si la configuracion no es valida.
    Simulator(const SimulationConfig& config, std::unique_ptr<IProcessSource> source);

    // Version normal: procesos aleatorios con la semilla dada.
    Simulator(const SimulationConfig& config, unsigned seed);

    CycleReport step();

    // Consultas del estado actual (para mostrarlo "en todo momento").
    int cycle() const;
    const SimulationConfig& config() const;
    std::string algorithmName() const;
    std::vector<MemoryEntry> memory() const;
    std::vector<Process> readyQueue() const;
    const std::deque<Process>& pendingQueue() const;
    const std::vector<Process>& finishedProcesses() const;
    const CycleReport& lastReport() const;
    Statistics statistics() const;

private:
    Process generateProcess();
    std::vector<MemoryEntry> makeEntries(const std::vector<MemoryBlock>& blocks) const;
    void sampleMemory(const std::vector<MemoryBlock>& blocks);

    SimulationConfig config_;
    std::unique_ptr<IMemoryAllocator> allocator_;
    RoundRobinScheduler scheduler_;
    std::unique_ptr<IProcessSource> source_;

    int cycle_ = 0;
    int lastGeneratedId_ = 0;
    std::deque<Process> pending_;
    std::vector<Process> finished_;
    CycleReport lastReport_;

    // Acumuladores de estadisticas
    int generated_ = 0;
    int admitted_ = 0;
    int cpuTimeUsed_ = 0;
    int blockedCycles_ = 0;
    long long sumTurnaround_ = 0;
    long long sumWait_ = 0;
    double sumOccupancy_ = 0;
    double peakOccupancy_ = 0;
    double sumInternalFragmentation_ = 0;
    double sumExternalFragmentation_ = 0;
};

}  // namespace simulator
