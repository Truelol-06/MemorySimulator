// Pruebas de la validacion de la configuracion.
#include <string>

#include "TestSupport.h"
#include "models/SimulationConfig.h"

using namespace simulator;

namespace {

void testDefaultConfigIsValid() {
    const SimulationConfig config;
    CHECK_EQ(validateConfig(config), std::string());
}

void testAllowedMemorySizes() {
    for (int memory : {1024, 4096, 8192}) {
        SimulationConfig config;
        config.memoryKb = memory;
        config.maxProcessSizeKb = 500;
        CHECK_EQ(validateConfig(config), std::string());
    }
    for (int memory : {0, 512, 1000, 2048, 16384, -4096}) {
        SimulationConfig config;
        config.memoryKb = memory;
        CHECK(!validateConfig(config).empty());
    }
}

void testQuantumAndLimits() {
    SimulationConfig config;
    config.quantum = 0;
    CHECK(!validateConfig(config).empty());

    config = SimulationConfig();
    config.maxProcessTime = 0;
    CHECK(!validateConfig(config).empty());

    config = SimulationConfig();
    config.maxProcessSizeKb = 0;
    CHECK(!validateConfig(config).empty());

    // El proceso mas grande no puede superar la memoria.
    config = SimulationConfig();
    config.memoryKb = 1024;
    config.maxProcessSizeKb = 1025;
    CHECK(!validateConfig(config).empty());
    config.maxProcessSizeKb = 1024;  // Justo del tamano de la memoria: permitido
    CHECK_EQ(validateConfig(config), std::string());
}

}  // namespace

int main() {
    RUN_TEST(testDefaultConfigIsValid);
    RUN_TEST(testAllowedMemorySizes);
    RUN_TEST(testQuantumAndLimits);
    return testsupport::finish("Config");
}
