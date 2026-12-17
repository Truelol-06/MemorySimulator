#include "MemoryView.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>

using simulator::MemoryEntry;

namespace {
constexpr double kLeftMargin = 14.0;
constexpr double kRightMargin = 14.0;
constexpr double kTopMargin = 26.0;     // Espacio para las marcas '#'
constexpr double kBottomMargin = 30.0;  // Espacio para la escala en KB
}  // namespace

MemoryView::MemoryView(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumHeight(140);
}

QColor MemoryView::colorForProcess(int processId) {
    // Angulo aureo: colores bien distintos para ids consecutivos.
    const int hue = (processId * 137) % 360;
    return QColor::fromHsv(hue, 120, 235);
}

void MemoryView::setMemory(const std::vector<MemoryEntry>& entries, int totalKb, bool buddyMode) {
    entries_ = entries;
    totalKb_ = totalKb;
    buddyMode_ = buddyMode;
    update();
}

void MemoryView::setHighlights(int servedId, int admittedId) {
    servedId_ = servedId;
    admittedId_ = admittedId;
    update();
}

QSize MemoryView::minimumSizeHint() const {
    return QSize(360, 140);
}

QSize MemoryView::sizeHint() const {
    return QSize(700, 172);
}

QRectF MemoryView::barRect() const {
    return QRectF(kLeftMargin, kTopMargin, width() - kLeftMargin - kRightMargin,
                  height() - kTopMargin - kBottomMargin);
}

bool MemoryView::areBuddies(std::size_t index) const {
    if (index + 1 >= entries_.size()) {
        return false;
    }
    const auto& a = entries_[index].block;
    const auto& b = entries_[index + 1].block;
    return a.size == b.size && a.start % (2 * a.size) == 0 && b.start == a.start + a.size;
}

int MemoryView::blockIndexAt(double x) const {
    const QRectF bar = barRect();
    if (totalKb_ <= 0 || x < bar.left() || x > bar.right()) {
        return -1;
    }
    const double kb = (x - bar.left()) / bar.width() * totalKb_;
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        const auto& b = entries_[i].block;
        if (kb >= b.start && kb < b.start + b.size) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void MemoryView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor("#0B0E12"));

    const QRectF bar = barRect();
    if (totalKb_ <= 0 || entries_.empty() || bar.width() <= 0) {
        p.setPen(QColor("#7B8797"));
        p.drawText(rect(), Qt::AlignCenter,
                   QStringLiteral("La memoria se mostrará al iniciar la simulación"));
        return;
    }

    QFont base = font();
    QFont small = base;
    small.setPointSizeF(base.pointSizeF() * 0.85);
    QFont bold = base;
    bold.setBold(true);

    auto xAt = [&](int kb) {
        return bar.left() + bar.width() * static_cast<double>(kb) / totalKb_;
    };

    // ---- Bloques (dentro de una barra de esquinas casi rectas) ----
    QPainterPath clip;
    clip.addRoundedRect(bar, 2, 2);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.save();
    p.setClipPath(clip);

    for (const MemoryEntry& e : entries_) {
        const auto& b = e.block;
        const double x1 = xAt(b.start);
        const double x2 = xAt(b.start + b.size);
        const QRectF r(x1, bar.top(), x2 - x1, bar.height());

        p.fillRect(r, b.isFree() ? QColor("#1A212A") : colorForProcess(b.processId));

        // Fragmentacion interna: parte del bloque que el proceso no pidio.
        if (!b.isFree() && b.requestedKb < b.size) {
            const double wx = x1 + (x2 - x1) * static_cast<double>(b.requestedKb) / b.size;
            p.fillRect(QRectF(wx, bar.top(), x2 - wx, bar.height()),
                       QBrush(QColor(0, 0, 0, 120), Qt::BDiagPattern));
        }

        // Separador fino entre bloques.
        p.setPen(QPen(QColor("#0B0E12"), 1.5));
        p.setBrush(Qt::NoBrush);
        p.drawRect(r);

        // Etiquetas segun el ancho disponible.
        const double w = r.width();
        if (!b.isFree()) {
            if (w >= 26) {
                p.setPen(QColor("#0B0D10"));
                p.setFont(bold);
                const QString text = (w >= 70)
                                         ? QStringLiteral("P%1\n%2 KB").arg(b.processId).arg(b.size)
                                         : QStringLiteral("P%1").arg(b.processId);
                p.drawText(r, Qt::AlignCenter, text);
            }
        } else if (w >= 56) {
            p.setPen(QColor("#AAB5C3"));
            p.setFont(small);
            p.drawText(r, Qt::AlignCenter, QStringLiteral("libre\n%1 KB").arg(b.size));
        }
    }
    p.restore();

    // Contorno exterior de la barra.
    p.setPen(QPen(QColor("#3A4656"), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(bar, 2, 2);

    // ---- Resaltados ----
    for (const MemoryEntry& e : entries_) {
        const auto& b = e.block;
        if (b.isFree()) {
            continue;
        }
        const QRectF r(xAt(b.start), bar.top(), xAt(b.start + b.size) - xAt(b.start), bar.height());
        if (b.processId == servedId_) {
            p.setPen(QPen(QColor("#F1F4F8"), 3));
            p.setBrush(Qt::NoBrush);
            p.drawRect(r.adjusted(1.5, 1.5, -1.5, -1.5));
        } else if (b.processId == admittedId_) {
            p.setPen(QPen(QColor("#60A5FA"), 3, Qt::DashLine));
            p.setBrush(Qt::NoBrush);
            p.drawRect(r.adjusted(1.5, 1.5, -1.5, -1.5));
        }
    }

    // ---- Marcas '#' entre buddies ----
    if (buddyMode_) {
        p.setFont(bold);
        p.setPen(QColor("#60A5FA"));
        for (std::size_t i = 0; i < entries_.size(); ++i) {
            if (areBuddies(i)) {
                const double x = xAt(entries_[i + 1].block.start);
                p.drawText(QRectF(x - 10, 2, 20, kTopMargin - 4), Qt::AlignCenter, QStringLiteral("#"));
            }
        }
    }

    // ---- Escala ----
    QFont scaleFont;
    scaleFont.setFamilies({QStringLiteral("Cascadia Mono"), QStringLiteral("Consolas"),
                           QStringLiteral("DejaVu Sans Mono"), QStringLiteral("Courier New")});
    scaleFont.setStyleHint(QFont::Monospace);
    scaleFont.setPointSizeF(base.pointSizeF() * 0.85);
    p.setFont(scaleFont);
    p.setPen(QColor("#9AA6B5"));
    for (int i = 0; i <= 4; ++i) {
        const int kb = totalKb_ * i / 4;
        const double x = xAt(kb);
        p.drawLine(QPointF(x, bar.bottom()), QPointF(x, bar.bottom() + 5));
        const QString label = QStringLiteral("%1 KB").arg(kb);
        Qt::Alignment align = Qt::AlignHCenter;
        QRectF box(x - 40, bar.bottom() + 5, 80, 16);
        if (i == 0) {
            box = QRectF(x, bar.bottom() + 5, 80, 16);
            align = Qt::AlignLeft;
        } else if (i == 4) {
            box = QRectF(x - 80, bar.bottom() + 5, 80, 16);
            align = Qt::AlignRight;
        }
        p.drawText(box, align | Qt::AlignVCenter, label);
    }
}

void MemoryView::mouseMoveEvent(QMouseEvent* event) {
    const int index = blockIndexAt(event->position().x());
    if (index < 0) {
        QToolTip::hideText();
        return;
    }
    const auto& e = entries_[static_cast<std::size_t>(index)];
    const auto& b = e.block;
    QString text;
    if (b.isFree()) {
        text = QStringLiteral("Hueco libre\nDirecciones: %1 – %2 KB\nTamaño: %3 KB")
                   .arg(b.start)
                   .arg(b.start + b.size - 1)
                   .arg(b.size);
    } else {
        text = QStringLiteral(
                   "Proceso %1\nDirecciones: %2 – %3 KB\nBloque: %4 KB (solicitó %5 KB, desperdicio %6 KB)\nCuanto restante: %7")
                   .arg(b.processId)
                   .arg(b.start)
                   .arg(b.start + b.size - 1)
                   .arg(b.size)
                   .arg(b.requestedKb)
                   .arg(b.internalWasteKb())
                   .arg(e.remainingTime);
    }
    QToolTip::showText(event->globalPosition().toPoint(), text, this);
}
