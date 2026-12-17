#pragma once

#include <QColor>
#include <QWidget>
#include <vector>

#include "simulation/CycleReport.h"

// Dibuja la memoria como una barra horizontal: cada bloque ocupa un ancho
// proporcional a su tamano. Los huecos son grises, cada proceso tiene su color,
// y la parte rayada de un bloque es fragmentacion interna (lo que sobra del
// bloque respecto a lo que el proceso pidio). En Buddy System se marca con '#'
// la frontera entre dos bloques que son buddies.
class MemoryView : public QWidget {
    Q_OBJECT

public:
    explicit MemoryView(QWidget* parent = nullptr);

    void setMemory(const std::vector<simulator::MemoryEntry>& entries, int totalKb, bool buddyMode);

    // servedId: proceso atendido en este ciclo (borde grueso).
    // admittedId: proceso que acaba de entrar a memoria (borde punteado).
    void setHighlights(int servedId, int admittedId);

    static QColor colorForProcess(int processId);

    QSize minimumSizeHint() const override;
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

private:
    QRectF barRect() const;
    int blockIndexAt(double x) const;
    bool areBuddies(std::size_t index) const;

    std::vector<simulator::MemoryEntry> entries_;
    int totalKb_ = 0;
    bool buddyMode_ = false;
    int servedId_ = 0;
    int admittedId_ = 0;
};
