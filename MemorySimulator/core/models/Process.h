#pragma once

namespace simulator {

// Estados por los que pasa un proceso durante la simulacion.
enum class ProcessState {
    Pending,   // Generado, esperando que haya memoria para entrar
    Ready,     // En memoria y formado en la cola de Round Robin
    Running,   // Recibiendo su turno de CPU en este ciclo
    Finished   // Termino su tiempo y libero su memoria
};

// Proceso simulado. Corresponde al formato del profesor [Id, tamano, cuanto]:
//   id             -> Id (siempre mayor que 0; el 0 se reserva para los huecos)
//   sizeKb         -> tamano de memoria solicitado, en KB
//   remainingTime  -> "cuanto" restante: unidades de tiempo que le faltan
struct Process {
    int id = 0;
    int sizeKb = 0;
    int totalTime = 0;       // Tiempo total que necesita (no cambia)
    int remainingTime = 0;   // Tiempo que le falta (baja con cada turno)
    ProcessState state = ProcessState::Pending;

    // Datos para las estadisticas (-1 = todavia no ocurre)
    int arrivalCycle = -1;    // Ciclo en que fue generado
    int admissionCycle = -1;  // Ciclo en que obtuvo memoria
    int finishCycle = -1;     // Ciclo en que termino
};

}  // namespace simulator
