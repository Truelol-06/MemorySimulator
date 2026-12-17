#pragma once

namespace simulator {

// Estadisticas acumuladas de la simulacion. Los "tiempos" estan en ciclos.
struct Statistics {
    int cycles = 0;                 // Ciclos simulados
    int generatedProcesses = 0;
    int admittedProcesses = 0;      // Procesos que obtuvieron memoria
    int finishedProcesses = 0;      // Procesos atendidos por completo
    int cpuTimeUsed = 0;            // Unidades de tiempo de CPU ejecutadas
    int blockedCycles = 0;          // Ciclos en que el proceso listo no cupo en memoria

    double averageTurnaround = 0;   // Tiempo medio de atencion: desde que se genera hasta que termina
    double averageWait = 0;         // Espera media por memoria: desde que se genera hasta que entra

    double averageMemoryOccupancy = 0;  // % medio de memoria ocupada (bloques ocupados / total)
    double peakMemoryOccupancy = 0;     // % maximo
    double averageInternalFragmentationKb = 0;  // KB desperdiciados dentro de bloques ocupados
    double averageExternalFragmentationKb = 0;  // KB libres que NO estan en el hueco mas grande
};

}  // namespace simulator
