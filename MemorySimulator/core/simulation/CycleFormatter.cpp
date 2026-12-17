#include "simulation/CycleFormatter.h"

#include <iomanip>
#include <sstream>

namespace simulator {

namespace {

std::string number(double value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << value;
    return out.str();
}

}  // namespace

std::string formatProcess(const Process& process) {
    return "[" + std::to_string(process.id) + "," + std::to_string(process.sizeKb) + "," +
           std::to_string(process.remainingTime) + "]";
}

std::string formatMemory(const std::vector<MemoryEntry>& memory) {
    std::string text;
    for (const MemoryEntry& entry : memory) {
        if (!text.empty()) {
            text += ' ';
        }
        text += "[" + std::to_string(entry.block.processId) + "," +
                std::to_string(entry.block.size) + "," + std::to_string(entry.remainingTime) + "]";
    }
    return text;
}

std::string formatQueue(const std::vector<Process>& queue) {
    if (queue.empty()) {
        return "(vacia)";
    }
    std::string text;
    for (const Process& p : queue) {
        if (!text.empty()) {
            text += ' ';
        }
        text += formatProcess(p);
    }
    return text;
}

std::vector<std::string> formatCycle(const CycleReport& report) {
    std::vector<std::string> lines;
    lines.push_back("=== Ciclo " + std::to_string(report.cycle) + " ===");

    if (report.admitted) {
        lines.push_back("Entra Proceso " + formatProcess(report.admittedProcess));
        lines.push_back(formatMemory(report.memoryAfterAdmission));
    } else if (report.blocked) {
        lines.push_back("Proceso " + formatProcess(report.blockedProcess) +
                        " espera: no hay hueco suficiente");
    }

    if (!report.turnExecuted) {
        lines.push_back("Cola RR vacia: no hay proceso que atender");
        lines.push_back(formatMemory(report.memoryFinal));
    } else {
        lines.push_back("Atendiendo proceso " + formatProcess(report.served));
        lines.push_back("Lista RR " + formatQueue(report.readyQueue));
        if (report.finished) {
            lines.push_back("Descargando proceso " + formatProcess(report.finishedProcess));
            lines.push_back(formatMemory(report.memoryAfterUnload));
            if (report.merges > 0) {
                lines.push_back("Condensando huecos");
                lines.push_back(formatMemory(report.memoryAfterMerge));
            }
        } else {
            lines.push_back(formatMemory(report.memoryFinal));
        }
    }

    lines.push_back("Proceso listo para entrar: " + formatProcess(report.nextPending));
    return lines;
}

std::vector<std::string> formatStatistics(const Statistics& s) {
    std::vector<std::string> lines;
    lines.push_back("Ciclos simulados: " + std::to_string(s.cycles));
    lines.push_back("Procesos generados: " + std::to_string(s.generatedProcesses));
    lines.push_back("Procesos que entraron a memoria: " + std::to_string(s.admittedProcesses));
    lines.push_back("Procesos atendidos (terminados): " + std::to_string(s.finishedProcesses));
    lines.push_back("Tiempo de CPU utilizado: " + std::to_string(s.cpuTimeUsed));
    lines.push_back("Ciclos con el proceso listo esperando memoria: " +
                    std::to_string(s.blockedCycles));
    lines.push_back("Tiempo medio de atencion (generacion a termino): " +
                    number(s.averageTurnaround) + " ciclos");
    lines.push_back("Espera media por memoria: " + number(s.averageWait) + " ciclos");
    lines.push_back("Ocupacion media de memoria: " + number(s.averageMemoryOccupancy) +
                    " % (maxima " + number(s.peakMemoryOccupancy) + " %)");
    lines.push_back("Fragmentacion interna media: " + number(s.averageInternalFragmentationKb) +
                    " KB");
    lines.push_back("Fragmentacion externa media: " + number(s.averageExternalFragmentationKb) +
                    " KB");
    return lines;
}

}  // namespace simulator
