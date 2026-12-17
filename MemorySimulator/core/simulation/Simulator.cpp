#include "simulation/Simulator.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "generation/ProcessGenerator.h"
#include "memory/BestFitAllocator.h"
#include "memory/BuddyAllocator.h"

namespace simulator {

namespace {

SimulationConfig validated(const SimulationConfig& config) {
    const std::string error = validateConfig(config);
    if (!error.empty()) {
        throw std::invalid_argument(error);
    }
    return config;
}

std::unique_ptr<IMemoryAllocator> makeAllocator(const SimulationConfig& config) {
    if (config.algorithm == MemoryAlgorithm::Buddy) {
        return std::make_unique<BuddyAllocator>(config.memoryKb);
    }
    return std::make_unique<BestFitAllocator>(config.memoryKb);
}

}  // namespace

Simulator::Simulator(const SimulationConfig& config, std::unique_ptr<IProcessSource> source)
    : config_(validated(config)),
      allocator_(makeAllocator(config_)),
      scheduler_(config_.quantum),
      source_(std::move(source)) {
    if (!source_) {
        throw std::invalid_argument("Simulator: falta la fuente de procesos");
    }
    // Desde el inicio hay un proceso listo para entrar.
    pending_.push_back(generateProcess());
}

Simulator::Simulator(const SimulationConfig& config, unsigned seed)
    : Simulator(validated(config),
                std::make_unique<ProcessGenerator>(config.maxProcessSizeKb,
                                                   config.maxProcessTime, seed)) {}

Process Simulator::generateProcess() {
    Process process = source_->next(cycle_);
    if (process.id <= lastGeneratedId_ || process.sizeKb < 1 ||
        process.sizeKb > config_.memoryKb || process.totalTime < 1) {
        throw std::runtime_error("Simulator: la fuente genero un proceso invalido");
    }
    lastGeneratedId_ = process.id;
    process.remainingTime = process.totalTime;
    process.state = ProcessState::Pending;
    process.arrivalCycle = cycle_;
    process.admissionCycle = -1;
    process.finishCycle = -1;
    ++generated_;
    return process;
}

CycleReport Simulator::step() {
    ++cycle_;
    CycleReport report;
    report.cycle = cycle_;

    // 1) Intentar que entre el proceso listo para entrar.
    const Process head = pending_.front();
    if (allocator_->allocate(head.id, head.sizeKb)) {
        Process process = head;
        pending_.pop_front();
        process.admissionCycle = cycle_;
        scheduler_.admit(process);  // Pasa al final de la cola de Round Robin
        process.state = ProcessState::Ready;
        report.admitted = true;
        report.admittedProcess = process;
        ++admitted_;
        sumWait_ += cycle_ - process.arrivalCycle;
    } else {
        report.blocked = true;
        report.blockedProcess = head;
        ++blockedCycles_;
    }
    report.memoryAfterAdmission = makeEntries(allocator_->snapshot());

    // 2) Turno de Round Robin.
    const TurnResult turn = scheduler_.runTurn();
    if (turn.executed) {
        report.turnExecuted = true;
        report.served = turn.before;
        report.timeUsed = turn.timeUsed;
        cpuTimeUsed_ += turn.timeUsed;
        report.readyQueue.assign(scheduler_.readyQueue().begin(), scheduler_.readyQueue().end());

        // 3) Si termino: descargar, liberar memoria y fusionar huecos.
        if (turn.finished) {
            Process done = turn.after;
            done.finishCycle = cycle_;
            report.finished = true;
            report.finishedProcess = done;

            const ReleaseResult released = allocator_->release(done.id);
            report.memoryAfterUnload = makeEntries(released.unmergedSnapshot);
            report.merges = released.merges;
            if (released.merges > 0) {
                report.memoryAfterMerge = makeEntries(allocator_->snapshot());
            }
            sumTurnaround_ += done.finishCycle - done.arrivalCycle;
            finished_.push_back(done);
        }
    }

    // 4) Siempre debe haber un proceso listo para entrar.
    if (pending_.empty()) {
        pending_.push_back(generateProcess());
    }

    const std::vector<MemoryBlock> finalBlocks = allocator_->snapshot();
    report.memoryFinal = makeEntries(finalBlocks);
    report.nextPending = pending_.front();
    sampleMemory(finalBlocks);

    lastReport_ = report;
    return report;
}

std::vector<MemoryEntry> Simulator::makeEntries(const std::vector<MemoryBlock>& blocks) const {
    std::map<int, int> remainingById;
    for (const Process& p : scheduler_.readyQueue()) {
        remainingById[p.id] = p.remainingTime;
    }
    std::vector<MemoryEntry> entries;
    entries.reserve(blocks.size());
    for (const MemoryBlock& block : blocks) {
        MemoryEntry entry;
        entry.block = block;
        const auto found = remainingById.find(block.processId);
        entry.remainingTime = (block.isFree() || found == remainingById.end()) ? 0 : found->second;
        entries.push_back(entry);
    }
    return entries;
}

void Simulator::sampleMemory(const std::vector<MemoryBlock>& blocks) {
    int used = 0;
    int waste = 0;
    int freeTotal = 0;
    int largestFree = 0;
    for (const MemoryBlock& b : blocks) {
        if (b.isFree()) {
            freeTotal += b.size;
            largestFree = std::max(largestFree, b.size);
        } else {
            used += b.size;
            waste += b.internalWasteKb();
        }
    }
    const double occupancy = 100.0 * used / config_.memoryKb;
    sumOccupancy_ += occupancy;
    peakOccupancy_ = std::max(peakOccupancy_, occupancy);
    sumInternalFragmentation_ += waste;
    sumExternalFragmentation_ += freeTotal - largestFree;
}

int Simulator::cycle() const {
    return cycle_;
}

const SimulationConfig& Simulator::config() const {
    return config_;
}

std::string Simulator::algorithmName() const {
    return allocator_->name();
}

std::vector<MemoryEntry> Simulator::memory() const {
    return makeEntries(allocator_->snapshot());
}

std::vector<Process> Simulator::readyQueue() const {
    return std::vector<Process>(scheduler_.readyQueue().begin(), scheduler_.readyQueue().end());
}

const std::deque<Process>& Simulator::pendingQueue() const {
    return pending_;
}

const std::vector<Process>& Simulator::finishedProcesses() const {
    return finished_;
}

const CycleReport& Simulator::lastReport() const {
    return lastReport_;
}

Statistics Simulator::statistics() const {
    Statistics s;
    s.cycles = cycle_;
    s.generatedProcesses = generated_;
    s.admittedProcesses = admitted_;
    s.finishedProcesses = static_cast<int>(finished_.size());
    s.cpuTimeUsed = cpuTimeUsed_;
    s.blockedCycles = blockedCycles_;
    if (!finished_.empty()) {
        s.averageTurnaround = static_cast<double>(sumTurnaround_) / static_cast<double>(finished_.size());
    }
    if (admitted_ > 0) {
        s.averageWait = static_cast<double>(sumWait_) / admitted_;
    }
    if (cycle_ > 0) {
        s.averageMemoryOccupancy = sumOccupancy_ / cycle_;
        s.peakMemoryOccupancy = peakOccupancy_;
        s.averageInternalFragmentationKb = sumInternalFragmentation_ / cycle_;
        s.averageExternalFragmentationKb = sumExternalFragmentation_ / cycle_;
    }
    return s;
}

}  // namespace simulator
