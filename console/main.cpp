// Interfaz de texto (version por lotes): ejecuta N ciclos y los imprime con el
// formato del profesor. Uso:  sim_console --help
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>

#include "Version.h"
#include "models/SimulationConfig.h"
#include "simulation/CycleFormatter.h"
#include "simulation/Simulator.h"

using namespace simulator;

namespace {

struct Options {
    SimulationConfig config;
    int cycles = 20;
    unsigned seed = 0;
    bool seedGiven = false;
    bool help = false;
};

void printHelp() {
    std::cout << "Uso: sim_console [opciones]\n"
                 "  --algo bestfit|buddy   Algoritmo de memoria (por defecto bestfit)\n"
                 "  --memory 1|4|8         Memoria en MB (por defecto 4)\n"
                 "  --quantum N            Cuanto del sistema (por defecto 2)\n"
                 "  --maxsize KB           Tamano maximo de proceso (por defecto 1024)\n"
                 "  --maxtime N            Cuanto maximo por proceso (por defecto 10)\n"
                 "  --cycles N             Ciclos a simular (por defecto 20)\n"
                 "  --seed S               Semilla (por defecto aleatoria)\n";
}

bool parseInt(const std::string& text, int& out) {
    try {
        std::size_t used = 0;
        out = std::stoi(text, &used);
        return used == text.size();
    } catch (...) {
        return false;
    }
}

bool parseArgs(int argc, char** argv, Options& options, std::string& error) {
    for (int i = 1; i < argc; ++i) {
        const std::string name = argv[i];
        if (name == "--help" || name == "-h") {
            options.help = true;
            return true;
        }
        if (i + 1 >= argc) {
            error = "Falta el valor de " + name;
            return false;
        }
        const std::string value = argv[++i];
        int number = 0;
        if (name == "--algo") {
            if (value == "bestfit") {
                options.config.algorithm = MemoryAlgorithm::BestFit;
            } else if (value == "buddy") {
                options.config.algorithm = MemoryAlgorithm::Buddy;
            } else {
                error = "Algoritmo desconocido: " + value + " (use bestfit o buddy)";
                return false;
            }
        } else if (name == "--memory" || name == "--quantum" || name == "--maxsize" ||
                   name == "--maxtime" || name == "--cycles" || name == "--seed") {
            if (!parseInt(value, number)) {
                error = "Valor no numerico para " + name + ": " + value;
                return false;
            }
            if (name == "--memory") {
                options.config.memoryKb = number * 1024;
            } else if (name == "--quantum") {
                options.config.quantum = number;
            } else if (name == "--maxsize") {
                options.config.maxProcessSizeKb = number;
            } else if (name == "--maxtime") {
                options.config.maxProcessTime = number;
            } else if (name == "--cycles") {
                options.cycles = number;
            } else {
                options.seed = static_cast<unsigned>(number);
                options.seedGiven = true;
            }
        } else {
            error = "Opcion desconocida: " + name;
            return false;
        }
    }
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    Options options;
    std::string error;
    if (!parseArgs(argc, argv, options, error)) {
        std::cerr << "Error: " << error << "\n\n";
        printHelp();
        return 2;
    }
    if (options.help) {
        printHelp();
        return 0;
    }
    if (options.cycles < 1) {
        std::cerr << "Error: --cycles debe ser de al menos 1\n";
        return 2;
    }
    if (!options.seedGiven) {
        std::random_device device;
        options.seed = device();
    }

    try {
        Simulator sim(options.config, options.seed);

        std::cout << appTitle() << " v" << appVersion() << "\n";
        std::cout << "Algoritmo: " << sim.algorithmName() << " | Memoria: " << options.config.memoryKb
                  << " KB | Cuanto: " << options.config.quantum
                  << " | Tamano maximo de proceso: " << options.config.maxProcessSizeKb
                  << " KB | Cuanto maximo por proceso: " << options.config.maxProcessTime
                  << " | Semilla: " << options.seed << "\n\n";
        std::cout << "Memoria inicial: " << formatMemory(sim.memory()) << "\n";
        std::cout << "Proceso listo para entrar: " << formatProcess(sim.pendingQueue().front())
                  << "\n\n";

        for (int i = 0; i < options.cycles; ++i) {
            for (const std::string& line : formatCycle(sim.step())) {
                std::cout << line << "\n";
            }
            std::cout << "\n";
        }

        std::cout << "=== Estadisticas ===\n";
        for (const std::string& line : formatStatistics(sim.statistics())) {
            std::cout << line << "\n";
        }
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
