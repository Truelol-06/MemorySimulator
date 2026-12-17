#include "scheduler/RoundRobinScheduler.h"

#include <algorithm>
#include <stdexcept>

namespace simulator {

RoundRobinScheduler::RoundRobinScheduler(int quantum) : quantum_(quantum) {
    if (quantum < 1) {
        throw std::invalid_argument("RoundRobinScheduler: el cuanto debe ser de al menos 1");
    }
}

bool RoundRobinScheduler::admit(Process process) {
    if (process.id <= 0 || process.remainingTime <= 0) {
        return false;
    }
    const bool alreadyQueued =
        std::any_of(queue_.begin(), queue_.end(),
                    [&process](const Process& p) { return p.id == process.id; });
    if (alreadyQueued) {
        return false;
    }
    process.state = ProcessState::Ready;
    queue_.push_back(process);
    return true;
}

TurnResult RoundRobinScheduler::runTurn() {
    TurnResult result;
    if (queue_.empty()) {
        return result;
    }

    // 1) Sacar al primero de la cola: pasa a ejecutarse.
    Process current = queue_.front();
    queue_.pop_front();
    current.state = ProcessState::Running;
    result.executed = true;
    result.before = current;

    // 2) Ejecutar como maximo un cuanto (menos si le falta menos).
    result.timeUsed = std::min(quantum_, current.remainingTime);
    current.remainingTime -= result.timeUsed;

    // 3) Si termino sale del sistema; si no, vuelve al final de la cola.
    if (current.remainingTime == 0) {
        current.state = ProcessState::Finished;
        result.finished = true;
    } else {
        current.state = ProcessState::Ready;
        queue_.push_back(current);
    }
    result.after = current;
    return result;
}

bool RoundRobinScheduler::empty() const {
    return queue_.empty();
}

int RoundRobinScheduler::quantum() const {
    return quantum_;
}

const std::deque<Process>& RoundRobinScheduler::readyQueue() const {
    return queue_;
}

}  // namespace simulator
