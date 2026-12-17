# Biblioteca con toda la logica de la simulacion. NO depende de Qt.
add_library(simcore STATIC
    Version.h
    Version.cpp
    models/Process.h
    models/MemoryBlock.h
    models/SimulationConfig.h
    memory/IMemoryAllocator.h
    memory/BestFitAllocator.h
    memory/BestFitAllocator.cpp
    memory/BuddyAllocator.h
    memory/BuddyAllocator.cpp
    scheduler/RoundRobinScheduler.h
    scheduler/RoundRobinScheduler.cpp
    generation/IProcessSource.h
    generation/ProcessGenerator.h
    generation/ProcessGenerator.cpp
    simulation/CycleReport.h
    simulation/Statistics.h
    simulation/Simulator.h
    simulation/Simulator.cpp
    simulation/CycleFormatter.h
    simulation/CycleFormatter.cpp
)

# Los demas modulos incluyen los encabezados como "models/Process.h", "memory/BestFit.h", etc.
target_include_directories(simcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
