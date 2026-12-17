#pragma once

#include <QMainWindow>
#include <QTimer>
#include <array>
#include <memory>

#include "simulation/Simulator.h"

class MemoryView;
class QComboBox;
class QFrame;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSlider;
class QSpinBox;
class QTableWidget;

// Ventana principal. Solo muestra y controla: toda la logica (algoritmos de
// memoria, Round Robin, generacion de procesos y estadisticas) vive en simcore.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onStart();
    void onPauseResume();
    void onStepOnce();
    void onFinish();
    void onReset();
    void onTick();
    void onSpeedChanged(int value);
    void onMemorySizeChanged();

private:
    enum class State { Idle, Running, Paused, Finished };

    void buildUi();
    QWidget* buildLeftPanel();
    QWidget* buildCenterPanel();
    QWidget* buildRightPanel();
    QWidget* buildBottomPanel();
    QWidget* buildStatusStrip();

    bool createSimulation();
    void advanceOneCycle();
    void refreshViews(const simulator::CycleReport* report);
    void updateStatistics(const simulator::Statistics* stats);
    void fillBlockTable(const std::vector<simulator::MemoryEntry>& memory);
    void fillQueueTable(const std::vector<simulator::Process>& queue);
    void showFinalStatistics();
    void clearViews();
    void setState(State state);
    int intervalForSlider(int value) const;
    void appendLog(const QStringList& lines);

    // Configuracion
    QComboBox* algorithmBox_ = nullptr;
    QComboBox* memoryBox_ = nullptr;
    QSpinBox* quantumSpin_ = nullptr;
    QSpinBox* maxSizeSpin_ = nullptr;
    QSpinBox* maxTimeSpin_ = nullptr;
    QSpinBox* seedSpin_ = nullptr;
    QSlider* speedSlider_ = nullptr;
    QLabel* speedLabel_ = nullptr;
    QFrame* configCard_ = nullptr;
    QLabel* configNote_ = nullptr;

    // Controles
    QPushButton* startButton_ = nullptr;
    QPushButton* pauseButton_ = nullptr;
    QPushButton* stepButton_ = nullptr;
    QPushButton* finishButton_ = nullptr;
    QPushButton* resetButton_ = nullptr;

    // Visualizacion
    std::array<QLabel*, 6> statusValues_{};   // Ciclo, algoritmo, memoria, cuanto, terminados, en memoria
    std::array<QLabel*, 12> statValues_{};    // Tarjetas de estadisticas
    QLabel* stateLabel_ = nullptr;
    QLabel* memoryTitle_ = nullptr;
    QLabel* memoryInfo_ = nullptr;
    MemoryView* memoryView_ = nullptr;
    QTableWidget* blockTable_ = nullptr;
    QLabel* runningLabel_ = nullptr;
    QLabel* entryLabel_ = nullptr;
    QLabel* nextLabel_ = nullptr;
    QTableWidget* queueTable_ = nullptr;
    QPlainTextEdit* logView_ = nullptr;

    std::unique_ptr<simulator::Simulator> sim_;
    QTimer timer_;
    State state_ = State::Idle;
};
