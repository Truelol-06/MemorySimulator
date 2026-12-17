#pragma once

#include <vector>

#include "models/MemoryBlock.h"
#include "models/Process.h"

namespace simulator {

// Un bloque de memoria junto con el tiempo que le falta al proceso que lo ocupa
// (0 para los huecos). Es lo que se imprime como [id, tamano, cuanto].
struct MemoryEntry {
    MemoryBlock block;
    int remainingTime = 0;
};

// Todo lo que ocurrio en un ciclo, en orden. La consola y la interfaz grafica
// solo leen este informe; no necesitan conocer los algoritmos.
struct CycleReport {
    int cycle = 0;

    // 1) Entrada de un proceso a memoria
    bool admitted = false;
    Process admittedProcess;
    bool blocked = false;           // El proceso listo para entrar no cupo y espera
    Process blockedProcess;
    std::vector<MemoryEntry> memoryAfterAdmission;

    // 2) Turno de Round Robin
    bool turnExecuted = false;
    Process served;                 // Proceso atendido, tal como entro al turno
    int timeUsed = 0;
    std::vector<Process> readyQueue;  // Lista RR despues del turno

    // 3) Si el proceso termino: descarga y fusion de huecos
    bool finished = false;
    Process finishedProcess;
    std::vector<MemoryEntry> memoryAfterUnload;  // Antes de fusionar
    int merges = 0;
    std::vector<MemoryEntry> memoryAfterMerge;   // Solo si hubo fusiones

    // 4) Estado al final del ciclo
    std::vector<MemoryEntry> memoryFinal;
    Process nextPending;            // Proceso listo para entrar en el siguiente ciclo
};

}  // namespace simulator
