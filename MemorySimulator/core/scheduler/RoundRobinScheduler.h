#pragma once

#include <deque>

#include "models/Process.h"

namespace simulator {

// Resultado de un turno de CPU.
struct TurnResult {
    bool executed = false;   // false si la cola de listos estaba vacia
    Process before;          // El proceso tal como entro al turno ("Atendiendo proceso ...")
    Process after;           // El proceso despues del turno (con su tiempo restante actualizado)
    int timeUsed = 0;        // Unidades de tiempo consumidas (nunca mas que el cuanto)
    bool finished = false;   // true si termino: no vuelve a la cola
};

// Round Robin: cola circular de procesos listos. Cada turno atiende al primero
// de la cola durante, como maximo, un cuanto. Si no termina, se forma al final.
//
// Solo se ocupa de la planificacion: no sabe nada de memoria.
class RoundRobinScheduler {
public:
    // quantum >= 1; si no, lanza std::invalid_argument.
    explicit RoundRobinScheduler(int quantum);

    // Forma un proceso al final de la cola. Devuelve false (sin cambiar nada) si el
    // id no es positivo, no le queda tiempo o ya esta en la cola.
    bool admit(Process process);

    // Ejecuta un turno completo. Si la cola esta vacia devuelve executed = false.
    TurnResult runTurn();

    bool empty() const;
    int quantum() const;
    const std::deque<Process>& readyQueue() const;

private:
    int quantum_;
    std::deque<Process> queue_;
};

}  // namespace simulator
