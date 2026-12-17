// Pruebas de Round Robin.
#include <random>
#include <stdexcept>
#include <vector>

#include "TestSupport.h"
#include "scheduler/RoundRobinScheduler.h"

using namespace simulator;

namespace {

Process makeProcess(int id, int sizeKb, int time) {
    Process p;
    p.id = id;
    p.sizeKb = sizeKb;
    p.totalTime = time;
    p.remainingTime = time;
    return p;
}

// Resultado de ejecutar la cola completa.
struct RunSummary {
    std::vector<int> order;     // Id del proceso atendido en cada turno
    std::vector<int> finished;  // Ids en el orden en que terminaron
    int turns = 0;
    int totalTimeUsed = 0;
    int longestTurn = 0;
};

RunSummary runUntilEmpty(RoundRobinScheduler& rr) {
    RunSummary summary;
    while (!rr.empty()) {
        const TurnResult turn = rr.runTurn();
        ++summary.turns;
        summary.order.push_back(turn.before.id);
        summary.totalTimeUsed += turn.timeUsed;
        if (turn.timeUsed > summary.longestTurn) {
            summary.longestTurn = turn.timeUsed;
        }
        if (turn.finished) {
            summary.finished.push_back(turn.after.id);
        }
    }
    return summary;
}

bool throwsForQuantum(int quantum) {
    try {
        RoundRobinScheduler rr(quantum);
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void testInvalidQuantum() {
    CHECK(throwsForQuantum(0));
    CHECK(throwsForQuantum(-3));
    CHECK(!throwsForQuantum(1));
}

// Cola vacia: no hay turno y no pasa nada raro.
void testEmptyQueue() {
    RoundRobinScheduler rr(2);
    CHECK(rr.empty());
    const TurnResult turn = rr.runTurn();
    CHECK(!turn.executed);
    CHECK(!turn.finished);
    CHECK_EQ(turn.timeUsed, 0);
    CHECK(rr.empty());
}

// Proceso que termina en un solo cuanto: usa solo el tiempo que le faltaba.
void testFinishesInOneQuantum() {
    RoundRobinScheduler rr(5);
    CHECK(rr.admit(makeProcess(1, 300, 3)));
    const TurnResult turn = rr.runTurn();
    CHECK(turn.executed);
    CHECK_EQ(turn.timeUsed, 3);  // Menos que el cuanto de 5
    CHECK(turn.finished);
    CHECK_EQ(turn.before.remainingTime, 3);
    CHECK_EQ(turn.after.remainingTime, 0);
    CHECK(turn.after.state == ProcessState::Finished);
    CHECK(rr.empty());  // No vuelve a la cola
}

// Proceso que necesita varios turnos: 5 unidades con cuanto 2 -> 2 + 2 + 1.
void testNeedsSeveralTurns() {
    RoundRobinScheduler rr(2);
    CHECK(rr.admit(makeProcess(1, 100, 5)));

    TurnResult t1 = rr.runTurn();
    CHECK_EQ(t1.timeUsed, 2);
    CHECK(!t1.finished);
    CHECK_EQ(t1.after.remainingTime, 3);
    CHECK(t1.after.state == ProcessState::Ready);
    CHECK_EQ(static_cast<int>(rr.readyQueue().size()), 1);  // Regreso a la cola
    CHECK_EQ(rr.readyQueue().front().remainingTime, 3);

    TurnResult t2 = rr.runTurn();
    CHECK_EQ(t2.timeUsed, 2);
    CHECK_EQ(t2.after.remainingTime, 1);
    CHECK(!t2.finished);

    TurnResult t3 = rr.runTurn();
    CHECK_EQ(t3.timeUsed, 1);
    CHECK(t3.finished);
    CHECK(rr.empty());
}

// Si el tiempo es multiplo exacto del cuanto, termina en el ultimo turno (no hay un turno extra).
void testExactMultipleOfQuantum() {
    RoundRobinScheduler rr(2);
    CHECK(rr.admit(makeProcess(1, 100, 4)));
    CHECK(!rr.runTurn().finished);
    const TurnResult second = rr.runTurn();
    CHECK(second.finished);
    CHECK_EQ(second.timeUsed, 2);
    CHECK(!rr.runTurn().executed);  // No hay un tercer turno
}

// Tres procesos de 4, 2 y 3 unidades con cuanto 2: orden 1,2,3,1,3.
void testRotationOrder() {
    RoundRobinScheduler rr(2);
    rr.admit(makeProcess(1, 100, 4));
    rr.admit(makeProcess(2, 100, 2));
    rr.admit(makeProcess(3, 100, 3));

    const RunSummary summary = runUntilEmpty(rr);
    CHECK((summary.order == std::vector<int>{1, 2, 3, 1, 3}));
    CHECK((summary.finished == std::vector<int>{2, 1, 3}));  // Terminan en este orden
    CHECK_EQ(summary.totalTimeUsed, 9);                      // 4 + 2 + 3
}

// El mismo conjunto con distintos cuantos.
void testDifferentQuantums() {
    const auto load = [](RoundRobinScheduler& rr) {
        rr.admit(makeProcess(1, 100, 4));
        rr.admit(makeProcess(2, 100, 2));
        rr.admit(makeProcess(3, 100, 3));
    };

    RoundRobinScheduler q1(1);  // Cuanto 1: un turno por unidad de tiempo
    load(q1);
    const RunSummary s1 = runUntilEmpty(q1);
    CHECK_EQ(s1.turns, 9);
    CHECK((s1.order == std::vector<int>{1, 2, 3, 1, 2, 3, 1, 3, 1}));
    CHECK_EQ(s1.totalTimeUsed, 9);

    RoundRobinScheduler q10(10);  // Cuanto grande: cada proceso termina en su primer turno
    load(q10);
    const RunSummary s10 = runUntilEmpty(q10);
    CHECK_EQ(s10.turns, 3);
    CHECK((s10.order == std::vector<int>{1, 2, 3}));
    CHECK_EQ(s10.totalTimeUsed, 9);
}

// Un proceso que llega a la mitad se forma al final de la cola.
void testNewProcessJoinsAtTheBack() {
    RoundRobinScheduler rr(2);
    rr.admit(makeProcess(1, 100, 4));
    rr.admit(makeProcess(2, 100, 4));
    rr.runTurn();  // Atiende al 1; cola: 2, 1
    CHECK(rr.admit(makeProcess(3, 100, 2)));
    std::vector<int> ids;
    for (const Process& p : rr.readyQueue()) {
        ids.push_back(p.id);
    }
    CHECK((ids == std::vector<int>{2, 1, 3}));
    CHECK(rr.readyQueue().back().state == ProcessState::Ready);
}

void testAdmitValidation() {
    RoundRobinScheduler rr(2);
    CHECK(!rr.admit(makeProcess(0, 100, 3)));  // Id invalido
    CHECK(!rr.admit(makeProcess(-1, 100, 3)));
    CHECK(!rr.admit(makeProcess(1, 100, 0)));  // Sin tiempo
    CHECK(rr.empty());
    CHECK(rr.admit(makeProcess(1, 100, 3)));
    CHECK(!rr.admit(makeProcess(1, 100, 3)));  // Duplicado
    CHECK_EQ(static_cast<int>(rr.readyQueue().size()), 1);
}

// Muchos procesos al azar: todos terminan exactamente una vez y el tiempo cuadra.
void testRandomizedWorkloads() {
    std::mt19937 rng(777);
    for (int quantum : {1, 2, 3, 7, 50}) {
        RoundRobinScheduler rr(quantum);
        const int count = 40;
        int expectedTotal = 0;
        for (int id = 1; id <= count; ++id) {
            const int time = static_cast<int>(rng() % 30u) + 1;
            expectedTotal += time;
            CHECK(rr.admit(makeProcess(id, 100, time)));
        }
        const RunSummary summary = runUntilEmpty(rr);
        CHECK_EQ(summary.totalTimeUsed, expectedTotal);
        CHECK(summary.longestTurn <= quantum);  // Ningun turno excede el cuanto
        CHECK_EQ(static_cast<int>(summary.finished.size()), count);
        std::vector<bool> seen(static_cast<std::size_t>(count) + 1, false);
        bool eachOnce = true;
        for (int id : summary.finished) {
            eachOnce = eachOnce && !seen[static_cast<std::size_t>(id)];
            seen[static_cast<std::size_t>(id)] = true;
        }
        CHECK(eachOnce);
    }
}

}  // namespace

int main() {
    RUN_TEST(testInvalidQuantum);
    RUN_TEST(testEmptyQueue);
    RUN_TEST(testFinishesInOneQuantum);
    RUN_TEST(testNeedsSeveralTurns);
    RUN_TEST(testExactMultipleOfQuantum);
    RUN_TEST(testRotationOrder);
    RUN_TEST(testDifferentQuantums);
    RUN_TEST(testNewProcessJoinsAtTheBack);
    RUN_TEST(testAdmitValidation);
    RUN_TEST(testRandomizedWorkloads);
    return testsupport::finish("RoundRobin");
}
