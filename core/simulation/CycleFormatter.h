#pragma once

#include <string>
#include <vector>

#include "models/Process.h"
#include "simulation/CycleReport.h"
#include "simulation/Statistics.h"

namespace simulator {

// "[id,tamano,cuanto]"
std::string formatProcess(const Process& process);

// "[1,300,10] [0,96,0] [5,500,9]" (cada bloque de memoria; los huecos llevan id 0)
std::string formatMemory(const std::vector<MemoryEntry>& memory);

// "[1,300,2] [6,256,10]" o "(vacia)"
std::string formatQueue(const std::vector<Process>& queue);

// Las lineas de un ciclo, en el orden y con el estilo del ejemplo del profesor.
std::vector<std::string> formatCycle(const CycleReport& report);

// Resumen final de estadisticas.
std::vector<std::string> formatStatistics(const Statistics& stats);

}  // namespace simulator
