#include "generation/ProcessGenerator.h"

#include <stdexcept>

namespace simulator {

ProcessGenerator::ProcessGenerator(int maxSizeKb, int maxTime, unsigned seed)
    : maxSizeKb_(maxSizeKb), maxTime_(maxTime), rng_(seed) {
    if (maxSizeKb < 1 || maxTime < 1) {
        throw std::invalid_argument("ProcessGenerator: los maximos deben ser de al menos 1");
    }
}

Process ProcessGenerator::next(int currentCycle) {
    Process process;
    process.id = nextId_++;
    process.sizeKb = 1 + static_cast<int>(rng_() % static_cast<unsigned>(maxSizeKb_));
    process.totalTime = 1 + static_cast<int>(rng_() % static_cast<unsigned>(maxTime_));
    process.remainingTime = process.totalTime;
    process.state = ProcessState::Pending;
    process.arrivalCycle = currentCycle;
    return process;
}

}  // namespace simulator
