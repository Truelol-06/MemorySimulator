#include "MainWindow.h"

#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QPaintEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPolygonF>
#include <QPushButton>
#include <QRegularExpression>
#include <QScreen>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QSplitter>
#include <QSyntaxHighlighter>
#include <QTableWidget>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QVBoxLayout>
#include <algorithm>
#include <random>

#include "MemoryView.h"
#include "Version.h"
#include "simulation/CycleFormatter.h"

using namespace simulator;

namespace {

// ---------------------------------------------------------------------------
// Hoja de estilos. Criterio general: superficies planas, lineas finas de 1 px
// como estructura, esquinas rectas en los contenedores y radio minimo en los
// controles. El color se reserva para informar (estado, procesos, eventos).
// ---------------------------------------------------------------------------

const char* kStyleSheet = R"(
QMainWindow, QWidget#central { background: #0B0E12; }

QWidget#header { background: #0E1217; border-bottom: 1px solid #222A34; }
QLabel#appTitle { color: #E8ECF1; }
QFrame#accentMark { background: #3B82F6; border: none; }
QLabel#headerState { color: #8793A3; font-size: 12px; }

QLabel { background: transparent; color: #E8ECF1; }
QLabel#sectionTitle { color: #B4BECB; font-size: 12px; font-weight: 600; }
QLabel#sectionInfo { color: #7B8797; font-size: 11px; }
QLabel#sectionNote { color: #C99A2E; font-size: 11px; }
QFrame#sectionRule { background: #1E2630; border: none; }
QLabel#fieldLabel { color: #9AA6B5; font-size: 12px; }
QLabel#speedEnd { color: #7B8797; font-size: 11px; }

QFrame#panel { background: #0F1318; border: 1px solid #222A34; }
QFrame#rule { background: #1E2630; border: none; }
QFrame#vRule { background: #222A34; border: none; }
QWidget#memoryWell { background: #0B0E12; border-bottom: 1px solid #222A34; }

QFrame#strip { background: #0F1318; border: 1px solid #222A34; }
QFrame#cellSep { background: #1E2630; border: none; }
QFrame#groupSep { background: #38465A; border: none; }
QLabel#cellCaption { color: #8793A3; font-size: 11px; }
QLabel#cellLead { color: #FFFFFF; font-size: 22px; font-weight: 600; }
QLabel#cellText { color: #E8ECF1; font-size: 16px; font-weight: 600; }
QLabel#cellValue { color: #E8ECF1; font-size: 15px; font-weight: 600; }

QLabel#statGroup { color: #B4BECB; font-size: 12px; font-weight: 600; }
QLabel#statCaption { color: #8793A3; font-size: 12px; }

QPushButton { background: #161C24; color: #E8ECF1; border: 1px solid #2C3644; border-radius: 3px; padding: 6px 12px; font-weight: 600; }
QPushButton:hover { background: #1E2631; }
QPushButton:pressed { background: #11161C; }
QPushButton:disabled { background: #0F1318; color: #566274; border-color: #1B222B; }

QPushButton#btnPrimary { background: #2563EB; border: 1px solid #3B7BFF; color: #FFFFFF; }
QPushButton#btnPrimary:hover { background: #3B82F6; }
QPushButton#btnPrimary:pressed { background: #1D4ED8; }
QPushButton#btnPrimary:disabled { background: #121C2E; border-color: #1A2740; color: #5A7194; }

QPushButton#btnPause { background: #161C24; border: 1px solid #3A4350; color: #E8ECF1; }
QPushButton#btnStep { background: #101C30; border: 1px solid #1F3A63; color: #9CC2FF; }
QPushButton#btnStep:hover { background: #162844; }
QPushButton#btnStop { background: #1E1315; border: 1px solid #5A2326; color: #FF9A9A; }
QPushButton#btnStop:hover { background: #2A1819; }
QPushButton#btnReset { background: transparent; border: 1px solid #2C3644; color: #A0AAB7; }
QPushButton#btnReset:hover { background: #161C24; color: #E8ECF1; }
QPushButton#btnPause:disabled, QPushButton#btnStep:disabled, QPushButton#btnStop:disabled, QPushButton#btnReset:disabled {
    background: #0F1318; color: #566274; border-color: #1B222B; }

QSlider::groove:horizontal { height: 4px; background: #232C37; border-radius: 2px; }
QSlider::sub-page:horizontal { background: #3B82F6; border-radius: 2px; }
QSlider::handle:horizontal { background: #E8ECF1; width: 8px; height: 16px; margin: -6px 0; border-radius: 2px; }
QSlider::handle:horizontal:hover { background: #FFFFFF; }

QTableWidget { background: #0F1318; alternate-background-color: #12171E; color: #DCE2EA; border: none; gridline-color: transparent; }
QHeaderView::section { background: #0F1318; color: #8793A3; padding: 6px 4px; border: none; border-bottom: 1px solid #222A34; font-weight: 600; font-size: 11px; }
QTableCornerButton::section { background: #0F1318; border: none; }

QPlainTextEdit { background: #0A0D11; color: #D5DBE3; border: none; selection-background-color: #1E3A66; }

QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #2C3644; border-radius: 2px; min-height: 28px; }
QScrollBar::handle:vertical:hover { background: #3C4859; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: #2C3644; border-radius: 2px; min-width: 28px; }
QScrollBar::handle:horizontal:hover { background: #3C4859; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }

QScrollArea, QWidget#leftPanel, QScrollArea > QWidget#qt_scrollarea_viewport { background: #0B0E12; border: none; }
QSplitter::handle { background: transparent; }
QToolTip { background: #161C24; color: #E8ECF1; border: 1px solid #2C3644; padding: 6px; }
QMessageBox { background: #0F1318; }
QMessageBox QLabel { color: #E8ECF1; }
)";

// Colores semanticos usados en los textos enriquecidos.
const char* kGreen = "#34D399";
const char* kBlue = "#60A5FA";
const char* kAmber = "#F59E0B";
const char* kRed = "#F87171";
const char* kPurple = "#C084FC";
const char* kMuted = "#8793A3";

QStringList monoFamilies() {
    return {QStringLiteral("Cascadia Mono"), QStringLiteral("Consolas"),
            QStringLiteral("DejaVu Sans Mono"), QStringLiteral("Courier New")};
}

QFont monoFont(qreal pointSize) {
    QFont font;
    font.setFamilies(monoFamilies());
    font.setStyleHint(QFont::Monospace);
    font.setPointSizeF(pointSize);
    return font;
}

QString processText(const Process& p) {
    return QString::fromStdString(formatProcess(p));
}

// Version para texto enriquecido (misma cadena, en tipografia de datos).
QString processHtml(const Process& p) {
    return QStringLiteral("<span style=\"font-family:'Cascadia Mono','Consolas','DejaVu Sans Mono',monospace;\">%1</span>")
        .arg(processText(p));
}

// ---------------------------------------------------------------------------
// Registro de eventos. La clasificacion solo mira el inicio de cada linea ya
// generada: no cambia el texto ni la forma de producirlo.
// ---------------------------------------------------------------------------

enum class LogKind { Blank, Cycle, Enter, Serve, Unload, Merge, Wait, Quiet, State, Plain };

LogKind classifyLine(const QString& text) {
    if (text.isEmpty()) {
        return LogKind::Blank;
    }
    if (text.startsWith(QStringLiteral("=== Ciclo"))) {
        return LogKind::Cycle;
    }
    if (text.startsWith(QStringLiteral("Entra Proceso"))) {
        return LogKind::Enter;
    }
    if (text.startsWith(QStringLiteral("Atendiendo proceso"))) {
        return LogKind::Serve;
    }
    if (text.startsWith(QStringLiteral("Descargando proceso"))) {
        return LogKind::Unload;
    }
    if (text.startsWith(QStringLiteral("Condensando huecos"))) {
        return LogKind::Merge;
    }
    if (text.contains(QStringLiteral("espera:"))) {
        return LogKind::Wait;
    }
    if (text.startsWith(QStringLiteral("Lista RR")) ||
        text.startsWith(QStringLiteral("Proceso listo para entrar")) ||
        text.startsWith(QStringLiteral("Algoritmo:")) || text.startsWith(QStringLiteral("Memoria inicial"))) {
        return LogKind::Quiet;
    }
    if (text.startsWith(QLatin1Char('['))) {
        return LogKind::State;  // Estado de la memoria: [proceso,tamano,restante] ...
    }
    return LogKind::Plain;
}

QColor logAccent(LogKind kind) {
    switch (kind) {
    case LogKind::Cycle: return QColor("#3B82F6");
    case LogKind::Enter: return QColor(kGreen);
    case LogKind::Serve: return QColor(kBlue);
    case LogKind::Unload: return QColor(kAmber);
    case LogKind::Merge: return QColor(kPurple);
    case LogKind::Wait: return QColor(kRed);
    default: return QColor();  // sin marca
    }
}

class LogHighlighter : public QSyntaxHighlighter {
public:
    explicit LogHighlighter(QTextDocument* document) : QSyntaxHighlighter(document) {}

protected:
    void highlightBlock(const QString& text) override {
        const LogKind kind = classifyLine(text);
        QTextCharFormat format;
        switch (kind) {
        case LogKind::Cycle:
            format.setForeground(QColor("#8FA3BC"));
            format.setFontWeight(QFont::Bold);
            break;
        case LogKind::Quiet:
            format.setForeground(QColor("#6F7B8A"));
            break;
        case LogKind::Enter:
        case LogKind::Serve:
        case LogKind::Unload:
        case LogKind::Merge:
        case LogKind::Wait:
            format.setForeground(logAccent(kind));
            break;
        default:
            format.setForeground(QColor("#D5DBE3"));
            break;
        }
        setFormat(0, static_cast<int>(text.length()), format);

        // Los datos [id,tamano,restante] destacan sobre la etiqueta del evento; en las
        // lineas de estado de memoria, los huecos (id 0) se atenuan.
        static const QRegularExpression token(QStringLiteral("\\[(\\d+),\\d+,\\d+\\]"));
        if (kind == LogKind::Quiet || kind == LogKind::Cycle || kind == LogKind::Blank) {
            return;
        }
        auto it = token.globalMatch(text);
        while (it.hasNext()) {
            const auto m = it.next();
            QTextCharFormat tokenFormat;
            if (kind == LogKind::State && m.captured(1) == QLatin1String("0")) {
                tokenFormat.setForeground(QColor("#566274"));
            } else {
                tokenFormat.setForeground(QColor("#F1F4F8"));
            }
            setFormat(static_cast<int>(m.capturedStart()), static_cast<int>(m.capturedLength()), tokenFormat);
        }
    }
};

// Consola: franja de color a la izquierda segun el tipo de evento y banda de
// fondo en los encabezados de ciclo.
class LogView : public QPlainTextEdit {
public:
    explicit LogView(QWidget* parent) : QPlainTextEdit(parent) {
        setFrameShape(QFrame::NoFrame);
        document()->setDocumentMargin(14);
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        {
            QPainter p(viewport());
            QTextBlock block = firstVisibleBlock();
            qreal top = blockBoundingGeometry(block).translated(contentOffset()).top();
            qreal bottom = top + blockBoundingRect(block).height();
            while (block.isValid() && top <= event->rect().bottom()) {
                if (block.isVisible() && bottom >= event->rect().top()) {
                    const LogKind kind = classifyLine(block.text());
                    const QRectF line(0, top, viewport()->width(), bottom - top);
                    if (kind == LogKind::Cycle) {
                        p.fillRect(line, QColor("#121A25"));
                    }
                    const QColor accent = logAccent(kind);
                    if (accent.isValid()) {
                        p.fillRect(QRectF(0, top, 3, bottom - top), accent);
                    }
                }
                block = block.next();
                top = bottom;
                bottom = top + blockBoundingRect(block).height();
            }
        }
        QPlainTextEdit::paintEvent(event);
    }
};

// ---------------------------------------------------------------------------
// Leyenda de la visualizacion de memoria: cada simbolo se dibuja igual que en
// MemoryView, asi que la leyenda y la barra no pueden contradecirse.
// ---------------------------------------------------------------------------

class LegendStrip : public QWidget {
public:
    enum class Kind { Colors, Free, Hatch, Served, Admitted, Buddy, Text };
    struct Item {
        Kind kind;
        QString text;
    };

    explicit LegendStrip(QWidget* parent) : QWidget(parent) {
        items_ = {{Kind::Colors, QStringLiteral("Proceso")},
                  {Kind::Free, QStringLiteral("Hueco libre")},
                  {Kind::Hatch, QStringLiteral("Fragmentación interna")},
                  {Kind::Served, QStringLiteral("Atendido en el ciclo")},
                  {Kind::Admitted, QStringLiteral("Ingresó en el ciclo")},
                  {Kind::Buddy, QStringLiteral("Bloques buddy")},
                  {Kind::Text, QStringLiteral("Tamaños y direcciones en KB")}};
        QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Minimum);
        policy.setHeightForWidth(true);
        setSizePolicy(policy);
    }

    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override { return layoutItems(width, nullptr); }
    QSize sizeHint() const override { return QSize(520, layoutItems(520, nullptr)); }
    // Dos filas: a partir del ancho minimo de la ventana la leyenda cabe en dos.
    QSize minimumSizeHint() const override { return QSize(240, 2 * kRowH + kRowGap); }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        layoutItems(width(), &p);
    }

private:
    static constexpr int kSwatchW = 20;
    static constexpr int kSwatchH = 12;
    static constexpr int kGap = 7;
    static constexpr int kSpacing = 20;
    static constexpr int kRowH = 18;
    static constexpr int kRowGap = 3;

    int layoutItems(int width, QPainter* p) const {
        QFont f = font();
        f.setPixelSize(11);
        const QFontMetrics fm(f);
        int x = 0;
        int y = 0;
        for (const Item& item : items_) {
            const bool swatch = item.kind != Kind::Text;
            const int textW = fm.horizontalAdvance(item.text);
            const int w = (swatch ? kSwatchW + kGap : 0) + textW;
            if (x > 0 && x + w > width) {
                x = 0;
                y += kRowH + kRowGap;
            }
            if (p) {
                drawItem(*p, f, item, x, y, textW);
            }
            x += w + kSpacing;
        }
        return y + kRowH;
    }

    void drawItem(QPainter& p, const QFont& f, const Item& item, int x, int y, int textW) const {
        const QRect sw(x, y + (kRowH - kSwatchH) / 2, kSwatchW, kSwatchH);
        int textX = x;
        switch (item.kind) {
        case Kind::Colors:
            p.fillRect(QRect(sw.left(), sw.top(), 6, kSwatchH), MemoryView::colorForProcess(1));
            p.fillRect(QRect(sw.left() + 7, sw.top(), 6, kSwatchH), MemoryView::colorForProcess(2));
            p.fillRect(QRect(sw.left() + 14, sw.top(), 6, kSwatchH), MemoryView::colorForProcess(3));
            break;
        case Kind::Free:
            p.fillRect(sw, QColor("#1A212A"));
            p.setPen(QColor("#33404F"));
            p.setBrush(Qt::NoBrush);
            p.drawRect(sw.adjusted(0, 0, -1, -1));
            break;
        case Kind::Hatch: {
            const QRect right(sw.left() + kSwatchW / 2, sw.top(), kSwatchW / 2, kSwatchH);
            p.fillRect(sw, MemoryView::colorForProcess(4));
            p.fillRect(right, QBrush(QColor(0, 0, 0, 120), Qt::BDiagPattern));
            break;
        }
        case Kind::Served:
            p.fillRect(sw, MemoryView::colorForProcess(5));
            p.setPen(QPen(QColor("#F1F4F8"), 2));
            p.setBrush(Qt::NoBrush);
            p.drawRect(sw.adjusted(1, 1, -1, -1));
            break;
        case Kind::Admitted:
            p.fillRect(sw, MemoryView::colorForProcess(6));
            p.setPen(QPen(QColor("#60A5FA"), 2, Qt::DashLine));
            p.setBrush(Qt::NoBrush);
            p.drawRect(sw.adjusted(1, 1, -1, -1));
            break;
        case Kind::Buddy: {
            QFont bold = f;
            bold.setBold(true);
            bold.setPixelSize(13);
            p.setFont(bold);
            p.setPen(QColor("#60A5FA"));
            p.drawText(sw, Qt::AlignCenter, QStringLiteral("#"));
            break;
        }
        case Kind::Text:
            break;
        }
        if (item.kind != Kind::Text) {
            textX += kSwatchW + kGap;
        }
        p.setFont(f);
        p.setPen(QColor("#9AA6B5"));
        p.drawText(QRect(textX, y, textW + 4, kRowH), Qt::AlignVCenter | Qt::AlignLeft, item.text);
    }

    std::vector<Item> items_;
};

// ---------------------------------------------------------------------------
// Iconos de los botones (se dibujan, para que sean uniformes y nitidos)
// ---------------------------------------------------------------------------

enum class IconKind { Play, Pause, Step, Stop, Reset };

QIcon makeIcon(IconKind kind, const QColor& color) {
    constexpr int size = 18;
    constexpr qreal ratio = 2.0;
    QPixmap pixmap(static_cast<int>(size * ratio), static_cast<int>(size * ratio));
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);

    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(color);

    switch (kind) {
    case IconKind::Play:
        p.drawPolygon(QPolygonF({QPointF(5, 3), QPointF(15, 9), QPointF(5, 15)}));
        break;
    case IconKind::Pause:
        p.drawRoundedRect(QRectF(4, 3, 3.6, 12), 1, 1);
        p.drawRoundedRect(QRectF(10.4, 3, 3.6, 12), 1, 1);
        break;
    case IconKind::Step:
        p.drawPolygon(QPolygonF({QPointF(3, 3), QPointF(11.5, 9), QPointF(3, 15)}));
        p.drawRoundedRect(QRectF(12.5, 3, 2.6, 12), 1, 1);
        break;
    case IconKind::Stop:
        p.drawRoundedRect(QRectF(4, 4, 10, 10), 1.5, 1.5);
        break;
    case IconKind::Reset:
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(QRectF(3.5, 3.5, 11, 11), 90 * 16, 280 * 16);
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawPolygon(QPolygonF({QPointF(9, 0.5), QPointF(9, 6.5), QPointF(13, 3.5)}));
        break;
    }
    p.end();
    return QIcon(pixmap);
}

// ---------------------------------------------------------------------------
// Componentes comunes
// ---------------------------------------------------------------------------

QLabel* makeSectionTitle(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("sectionTitle");
    return label;
}

QLabel* makeSectionInfo(const QString& text, QWidget* parent, const char* name = "sectionInfo") {
    auto* label = new QLabel(text, parent);
    label->setObjectName(name);
    label->setTextFormat(Qt::RichText);
    return label;
}

// Titulo independiente ARRIBA del contenedor, seguido de un filete que ocupa el
// resto de la fila (nunca encima de un borde). `info` es un texto auxiliar a la derecha.
QWidget* makeSection(QLabel* title, QWidget* content, QWidget* parent, QLabel* info = nullptr) {
    auto* section = new QWidget(parent);
    auto* layout = new QVBoxLayout(section);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(7);

    auto* row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(10);
    row->addWidget(title);
    auto* rule = new QFrame(section);
    rule->setObjectName("sectionRule");
    rule->setFixedHeight(1);
    rule->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    row->addWidget(rule, 1, Qt::AlignVCenter);
    if (info) {
        row->addWidget(info);
    }
    layout->addLayout(row);
    layout->addWidget(content, 1);
    return section;
}

QFrame* makePanel(QWidget* parent, const char* name = "panel") {
    auto* panel = new QFrame(parent);
    panel->setObjectName(name);
    return panel;
}

QFrame* makeRule(QWidget* parent) {
    auto* rule = new QFrame(parent);
    rule->setObjectName("rule");
    rule->setFixedHeight(1);
    return rule;
}

QLabel* makeFieldLabel(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName("fieldLabel");
    return label;
}

// Bloque de dos lineas: titulo pequeno en gris y, debajo, el valor.
QString field(const QString& title, const QString& value) {
    return QStringLiteral("<div style='color:%1;font-size:11px;'>%2</div>"
                          "<div style='margin-top:4px;font-size:13px;'>%3</div>")
        .arg(QString::fromLatin1(kMuted), title, value);
}

QTableWidgetItem* centered(const QString& text) {
    auto* item = new QTableWidgetItem(text);
    item->setTextAlignment(Qt::AlignCenter);
    item->setFont(monoFont(9.5));
    return item;
}

void setupTable(QTableWidget* table, const QStringList& headers) {
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setFrameShape(QFrame::NoFrame);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(27);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setMinimumSectionSize(54);
    table->setFocusPolicy(Qt::NoFocus);
}

void styleProcessCell(QTableWidgetItem* item, int processId) {
    item->setBackground(MemoryView::colorForProcess(processId));
    item->setForeground(QColor("#0B0D10"));
    QFont font = item->font();
    font.setBold(true);
    item->setFont(font);
}

QString stateHtml(const char* color, const QString& text) {
    return QStringLiteral("<span style='color:%1'>&#9679;</span>&nbsp;&nbsp;%2")
        .arg(QString::fromLatin1(color), text);
}

}  // namespace

// ---------------------------------------------------------------------------
// Construccion
// ---------------------------------------------------------------------------

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QString::fromStdString(simulator::appTitle()));

    int width = 1440;
    int height = 900;
    if (const QScreen* screen = QGuiApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        width = std::min(width, static_cast<int>(available.width() * 0.96));
        height = std::min(height, static_cast<int>(available.height() * 0.94));
    }
    resize(width, height);
    setMinimumWidth(1180);  // el alto minimo lo determina el contenido

    setStyleSheet(kStyleSheet);
    buildUi();

    connect(&timer_, &QTimer::timeout, this, &MainWindow::onTick);
    onSpeedChanged(speedSlider_->value());
    onMemorySizeChanged();
    setState(State::Idle);
    refreshViews(nullptr);
}

void MainWindow::buildUi() {
    auto* central = new QWidget(this);
    central->setObjectName("central");
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Encabezado: el indicador azul ocupa toda la altura y queda pegado al borde.
    auto* header = new QWidget(central);
    header->setObjectName("header");
    header->setFixedHeight(42);
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 20, 1);
    headerLayout->setSpacing(0);
    auto* mark = new QFrame(header);
    mark->setObjectName("accentMark");
    mark->setFixedWidth(4);
    auto* title = new QLabel(QStringLiteral("SIMULADOR DE MEMORIA Y PLANIFICACIÓN DE PROCESOS"), header);
    title->setObjectName("appTitle");
    QFont titleFont = title->font();
    titleFont.setPixelSize(14);
    titleFont.setWeight(QFont::DemiBold);
    titleFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.3);
    title->setFont(titleFont);
    stateLabel_ = new QLabel(header);
    stateLabel_->setObjectName("headerState");
    stateLabel_->setTextFormat(Qt::RichText);
    headerLayout->addWidget(mark);
    headerLayout->addSpacing(18);
    headerLayout->addWidget(title);
    headerLayout->addStretch();
    headerLayout->addWidget(stateLabel_);
    root->addWidget(header);

    auto* body = new QWidget(central);
    auto* bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(14, 8, 14, 10);
    bodyLayout->setSpacing(9);

    bodyLayout->addWidget(buildStatusStrip());

    auto* vertical = new QSplitter(Qt::Vertical, body);
    vertical->setChildrenCollapsible(false);
    vertical->setHandleWidth(8);

    auto* top = new QWidget(vertical);
    auto* topLayout = new QHBoxLayout(top);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(14);
    topLayout->addWidget(buildLeftPanel());
    topLayout->addWidget(buildCenterPanel(), 1);
    topLayout->addWidget(buildRightPanel());

    vertical->addWidget(top);
    vertical->addWidget(buildBottomPanel());
    vertical->setStretchFactor(0, 4);
    vertical->setStretchFactor(1, 1);
    vertical->setSizes({660, 190});

    bodyLayout->addWidget(vertical, 1);
    root->addWidget(body, 1);
    setCentralWidget(central);
}

// Resumen superior: una sola franja con tres grupos separados por filetes
// (estado de la simulacion | parametros | conteo de procesos).
QWidget* MainWindow::buildStatusStrip() {
    auto* strip = new QFrame(this);
    strip->setObjectName("strip");
    auto* layout = new QHBoxLayout(strip);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    struct Cell {
        QString caption;
        const char* valueName;
        int stretch;
    };
    const Cell cells[] = {{QStringLiteral("Ciclo"), "cellLead", 2},
                          {QStringLiteral("Algoritmo activo"), "cellText", 3},
                          {QStringLiteral("Memoria total"), "cellValue", 2},
                          {QStringLiteral("Cuanto del sistema"), "cellValue", 2},
                          {QStringLiteral("Procesos terminados"), "cellValue", 2},
                          {QStringLiteral("Procesos en memoria"), "cellValue", 2}};
    for (int i = 0; i < 6; ++i) {
        if (i > 0) {
            auto* sep = new QFrame(strip);
            sep->setObjectName(i % 2 == 0 ? "groupSep" : "cellSep");
            sep->setFixedWidth(1);
            layout->addWidget(sep);
        }
        auto* cell = new QWidget(strip);
        auto* cellLayout = new QVBoxLayout(cell);
        cellLayout->setContentsMargins(16, 5, 16, 6);
        cellLayout->setSpacing(1);
        auto* caption = new QLabel(cells[i].caption, cell);
        caption->setObjectName("cellCaption");
        auto* value = new QLabel(QStringLiteral("—"), cell);
        value->setObjectName(cells[i].valueName);
        if (i != 1) {
            value->setFont(monoFont(i == 0 ? 15.0 : 11.0));  // el tamano lo fija la hoja de estilos
        }
        cellLayout->addWidget(caption);
        cellLayout->addWidget(value);
        statusValues_[static_cast<std::size_t>(i)] = value;
        layout->addWidget(cell, cells[i].stretch);
    }
    return strip;
}

QWidget* MainWindow::buildLeftPanel() {
    auto* panel = new QWidget();
    panel->setObjectName("leftPanel");
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 8, 0);
    layout->setSpacing(12);

    // ---- Configuracion ----
    configCard_ = makePanel(panel);
    // Dos columnas con la etiqueta sobre cada campo: los seis parametros caben en tres filas.
    auto* form = new QGridLayout(configCard_);
    form->setContentsMargins(14, 11, 14, 13);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(9);
    form->setColumnStretch(0, 1);
    form->setColumnStretch(1, 1);

    algorithmBox_ = new QComboBox(configCard_);
    algorithmBox_->addItem(QStringLiteral("Mejor Ajuste"), static_cast<int>(MemoryAlgorithm::BestFit));
    algorithmBox_->addItem(QStringLiteral("Buddy System"), static_cast<int>(MemoryAlgorithm::Buddy));

    memoryBox_ = new QComboBox(configCard_);
    for (int kb : kAllowedMemorySizesKb) {
        memoryBox_->addItem(QStringLiteral("%1 MB").arg(kb / 1024), kb);
    }
    memoryBox_->setCurrentIndex(1);  // 4 MB

    quantumSpin_ = new QSpinBox(configCard_);
    quantumSpin_->setRange(1, 100);
    quantumSpin_->setValue(2);

    maxSizeSpin_ = new QSpinBox(configCard_);
    maxSizeSpin_->setSuffix(QStringLiteral(" KB"));
    maxSizeSpin_->setRange(1, 4096);
    maxSizeSpin_->setValue(512);

    maxTimeSpin_ = new QSpinBox(configCard_);
    maxTimeSpin_->setRange(1, 100);
    maxTimeSpin_->setValue(10);

    seedSpin_ = new QSpinBox(configCard_);
    seedSpin_->setRange(0, 999999);
    seedSpin_->setSpecialValueText(QStringLiteral("aleatoria"));
    seedSpin_->setValue(0);

    for (QWidget* field : std::initializer_list<QWidget*>{algorithmBox_, memoryBox_, quantumSpin_,
                                                           maxSizeSpin_, maxTimeSpin_, seedSpin_}) {
        field->setMinimumHeight(27);
    }

    auto addCell = [&](int row, int column, const QString& label, QWidget* editor) {
        auto* cell = new QWidget(configCard_);
        auto* cellLayout = new QVBoxLayout(cell);
        cellLayout->setContentsMargins(0, 0, 0, 0);
        cellLayout->setSpacing(3);
        cellLayout->addWidget(makeFieldLabel(label, cell));
        cellLayout->addWidget(editor);
        form->addWidget(cell, row, column);
    };
    addCell(0, 0, QStringLiteral("Algoritmo"), algorithmBox_);
    addCell(0, 1, QStringLiteral("Memoria total"), memoryBox_);
    addCell(1, 0, QStringLiteral("Cuanto del sistema"), quantumSpin_);
    addCell(1, 1, QStringLiteral("Semilla"), seedSpin_);
    addCell(2, 0, QStringLiteral("Memoria máx. proceso"), maxSizeSpin_);
    addCell(2, 1, QStringLiteral("Cuanto máx. proceso"), maxTimeSpin_);
    configNote_ = makeSectionInfo(QStringLiteral("Bloqueada durante la simulación"), panel, "sectionNote");
    layout->addWidget(
        makeSection(makeSectionTitle(QStringLiteral("Configuración"), panel), configCard_, panel, configNote_));

    connect(memoryBox_, &QComboBox::currentIndexChanged, this, &MainWindow::onMemorySizeChanged);

    // ---- Controles ----
    auto* controls = new QWidget(panel);
    auto* grid = new QGridLayout(controls);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(7);

    auto makeButton = [&](const QString& text, const char* name, IconKind icon, const QColor& color) {
        auto* button = new QPushButton(text, controls);
        button->setObjectName(name);
        button->setIcon(makeIcon(icon, color));
        button->setIconSize(QSize(18, 18));
        button->setMinimumHeight(31);
        button->setCursor(Qt::PointingHandCursor);
        return button;
    };
    startButton_ = makeButton(QStringLiteral("Iniciar"), "btnPrimary", IconKind::Play, QColor("#FFFFFF"));
    pauseButton_ = makeButton(QStringLiteral("Pausar"), "btnPause", IconKind::Pause, QColor("#F5B942"));
    stepButton_ = makeButton(QStringLiteral("Un ciclo"), "btnStep", IconKind::Step, QColor("#9CC2FF"));
    finishButton_ = makeButton(QStringLiteral("Finalizar"), "btnStop", IconKind::Stop, QColor("#FF8585"));
    resetButton_ = makeButton(QStringLiteral("Reiniciar"), "btnReset", IconKind::Reset, QColor("#A0AAB7"));
    grid->addWidget(startButton_, 0, 0, 1, 2);
    grid->addWidget(pauseButton_, 1, 0);
    grid->addWidget(stepButton_, 1, 1);
    grid->addWidget(finishButton_, 2, 0);
    grid->addWidget(resetButton_, 2, 1);

    // Velocidad (siempre editable): una fila con el valor y otra con el deslizador.
    auto* speedRule = makeRule(controls);
    grid->addWidget(speedRule, 3, 0, 1, 2);
    auto* speedHead = new QHBoxLayout();
    speedHead->setContentsMargins(0, 2, 0, 0);
    speedHead->addWidget(makeFieldLabel(QStringLiteral("Velocidad de simulación"), controls));
    speedHead->addStretch();
    speedLabel_ = new QLabel(controls);
    speedLabel_->setTextFormat(Qt::RichText);
    speedHead->addWidget(speedLabel_);
    grid->addLayout(speedHead, 4, 0, 1, 2);
    speedSlider_ = new QSlider(Qt::Horizontal, controls);
    speedSlider_->setRange(1, 20);
    speedSlider_->setValue(10);
    auto* slow = new QLabel(QStringLiteral("Lenta"), controls);
    slow->setObjectName("speedEnd");
    auto* fast = new QLabel(QStringLiteral("Rápida"), controls);
    fast->setObjectName("speedEnd");
    auto* speedRow = new QHBoxLayout();
    speedRow->setContentsMargins(0, 0, 0, 0);
    speedRow->setSpacing(8);
    speedRow->addWidget(slow);
    speedRow->addWidget(speedSlider_, 1);
    speedRow->addWidget(fast);
    grid->addLayout(speedRow, 5, 0, 1, 2);
    connect(speedSlider_, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);

    layout->addWidget(makeSection(makeSectionTitle(QStringLiteral("Control de simulación"), panel), controls, panel));
    layout->addStretch();

    connect(startButton_, &QPushButton::clicked, this, &MainWindow::onStart);
    connect(pauseButton_, &QPushButton::clicked, this, &MainWindow::onPauseResume);
    connect(stepButton_, &QPushButton::clicked, this, &MainWindow::onStepOnce);
    connect(finishButton_, &QPushButton::clicked, this, &MainWindow::onFinish);
    connect(resetButton_, &QPushButton::clicked, this, &MainWindow::onReset);

    // Solo si la ventana es muy baja, el panel se desplaza en lugar de recortarse.
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumWidth(318);
    scroll->setMaximumWidth(346);
    scroll->setWidget(panel);
    return scroll;
}

QWidget* MainWindow::buildCenterPanel() {
    auto* card = makePanel(this, "panel");
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Zona superior (pozo oscuro): barra de memoria y su leyenda.
    auto* well = new QWidget(card);
    well->setObjectName("memoryWell");
    auto* wellLayout = new QVBoxLayout(well);
    wellLayout->setContentsMargins(6, 6, 6, 10);
    wellLayout->setSpacing(6);
    memoryView_ = new MemoryView(well);
    wellLayout->addWidget(memoryView_);
    auto* legend = new LegendStrip(well);
    auto* legendRow = new QHBoxLayout();
    legendRow->setContentsMargins(10, 0, 10, 0);
    legendRow->addWidget(legend);
    wellLayout->addLayout(legendRow);
    layout->addWidget(well);

    blockTable_ = new QTableWidget(card);
    setupTable(blockTable_, {QStringLiteral("Inicio"), QStringLiteral("Fin"), QStringLiteral("Bloque"),
                             QStringLiteral("Estado"), QStringLiteral("Proceso"),
                             QStringLiteral("Solicit."), QStringLiteral("Desperd."),
                             QStringLiteral("Restante")});
    const QStringList fullNames = {QStringLiteral("Dirección inicial (KB)"),
                                   QStringLiteral("Dirección final (KB)"),
                                   QStringLiteral("Tamaño del bloque (KB)"),
                                   QStringLiteral("Estado del bloque"),
                                   QStringLiteral("Proceso que lo ocupa"),
                                   QStringLiteral("Memoria solicitada por el proceso (KB)"),
                                   QStringLiteral("Desperdicio: fragmentación interna (KB)"),
                                   QStringLiteral("Cuanto restante del proceso")};
    for (int i = 0; i < fullNames.size(); ++i) {
        blockTable_->horizontalHeaderItem(i)->setToolTip(fullNames[i]);
    }
    blockTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    blockTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    blockTable_->setMinimumHeight(100);
    layout->addWidget(blockTable_, 1);

    memoryTitle_ = makeSectionTitle(QStringLiteral("Memoria"), this);
    memoryInfo_ = makeSectionInfo(QString(), this);
    return makeSection(memoryTitle_, card, this, memoryInfo_);
}

QWidget* MainWindow::buildRightPanel() {
    auto* panel = new QWidget(this);
    panel->setMinimumWidth(310);
    panel->setMaximumWidth(360);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    // Ultimo ciclo: tres registros separados por filetes (sin tarjetas anidadas).
    auto* cycleCard = makePanel(panel);
    auto* cycleLayout = new QVBoxLayout(cycleCard);
    cycleLayout->setContentsMargins(0, 0, 0, 0);
    cycleLayout->setSpacing(0);
    entryLabel_ = new QLabel(cycleCard);
    runningLabel_ = new QLabel(cycleCard);
    nextLabel_ = new QLabel(cycleCard);
    int n = 0;
    for (QLabel* label : {entryLabel_, runningLabel_, nextLabel_}) {
        if (n++ > 0) {
            cycleLayout->addWidget(makeRule(cycleCard));
        }
        label->setWordWrap(true);
        label->setTextFormat(Qt::RichText);
        label->setContentsMargins(14, 10, 14, 11);
        cycleLayout->addWidget(label);
    }
    layout->addWidget(makeSection(makeSectionTitle(QStringLiteral("Último ciclo"), panel), cycleCard, panel));

    auto* queueCard = makePanel(panel);
    auto* queueLayout = new QVBoxLayout(queueCard);
    queueLayout->setContentsMargins(0, 0, 0, 0);
    queueTable_ = new QTableWidget(queueCard);
    setupTable(queueTable_, {QStringLiteral("Turno"), QStringLiteral("Id"), QStringLiteral("Tamaño"),
                             QStringLiteral("Restante")});
    queueTable_->setMinimumHeight(100);
    queueLayout->addWidget(queueTable_);
    layout->addWidget(makeSection(makeSectionTitle(QStringLiteral("Cola Round Robin"), panel), queueCard, panel), 1);
    return panel;
}

QWidget* MainWindow::buildBottomPanel() {
    auto* panel = new QWidget(this);
    auto* layout = new QHBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    // ---- Registro de eventos (consola) ----
    auto* logCard = makePanel(panel);
    auto* logLayout = new QVBoxLayout(logCard);
    logLayout->setContentsMargins(0, 0, 0, 0);
    auto* log = new LogView(logCard);
    logView_ = log;
    logView_->setReadOnly(true);
    logView_->setMaximumBlockCount(5000);
    logView_->setFont(monoFont(9.5));
    new LogHighlighter(logView_->document());
    logLayout->addWidget(logView_);
    layout->addWidget(makeSection(makeSectionTitle(QStringLiteral("Registro de eventos"), panel), logCard, panel), 4);

    // ---- Estadisticas agrupadas por categoria (indices de statValues_ sin cambios) ----
    const QStringList captions = {
        QStringLiteral("Ciclos"),        QStringLiteral("Generados"),
        QStringLiteral("Admitidos"),     QStringLiteral("Atendidos"),
        QStringLiteral("CPU usado"),     QStringLiteral("En espera"),
        QStringLiteral("Atención media"), QStringLiteral("Espera media"),
        QStringLiteral("Ocup. media"),   QStringLiteral("Ocup. máx."),
        QStringLiteral("Frag. interna"), QStringLiteral("Frag. externa")};
    const QStringList tips = {
        QStringLiteral("Ciclos simulados"),
        QStringLiteral("Procesos generados"),
        QStringLiteral("Procesos que entraron a memoria"),
        QStringLiteral("Procesos atendidos (terminados)"),
        QStringLiteral("Tiempo de CPU utilizado"),
        QStringLiteral("Ciclos con el proceso listo esperando memoria"),
        QStringLiteral("Tiempo medio de atención (de la generación al término)"),
        QStringLiteral("Espera media por memoria"),
        QStringLiteral("Ocupación media de memoria"),
        QStringLiteral("Ocupación máxima de memoria"),
        QStringLiteral("Fragmentación interna media"),
        QStringLiteral("Fragmentación externa media")};

    struct Group {
        QString title;
        std::vector<int> ids;
        int stretch;
    };
    const std::vector<Group> groups = {{QStringLiteral("Rendimiento"), {0, 4, 6, 7}, 30},
                                       {QStringLiteral("Procesos"), {1, 2, 3, 5}, 22},
                                       {QStringLiteral("Memoria"), {8, 9}, 24},
                                       {QStringLiteral("Fragmentación"), {10, 11}, 26}};

    auto* statsCard = makePanel(panel);
    auto* statsLayout = new QHBoxLayout(statsCard);
    statsLayout->setContentsMargins(0, 0, 0, 0);
    statsLayout->setSpacing(0);
    for (std::size_t g = 0; g < groups.size(); ++g) {
        if (g > 0) {
            auto* vrule = new QFrame(statsCard);
            vrule->setObjectName("vRule");
            vrule->setFixedWidth(1);
            statsLayout->addWidget(vrule);
        }
        auto* column = new QWidget(statsCard);
        auto* columnLayout = new QVBoxLayout(column);
        columnLayout->setContentsMargins(12, 9, 12, 9);
        columnLayout->setSpacing(5);
        auto* groupTitle = new QLabel(groups[g].title, column);
        groupTitle->setObjectName("statGroup");
        columnLayout->addWidget(groupTitle);
        columnLayout->addWidget(makeRule(column));

        auto* rows = new QGridLayout();
        rows->setContentsMargins(0, 2, 0, 0);
        rows->setHorizontalSpacing(8);
        rows->setVerticalSpacing(5);
        int row = 0;
        for (int id : groups[g].ids) {
            auto* caption = new QLabel(captions[id], column);
            caption->setObjectName("statCaption");
            caption->setToolTip(tips[id]);
            auto* value = new QLabel(QStringLiteral("—"), column);
            value->setTextFormat(Qt::RichText);
            value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            value->setFont(monoFont(10.5));
            value->setToolTip(tips[id]);
            statValues_[static_cast<std::size_t>(id)] = value;
            rows->addWidget(caption, row, 0);
            rows->addWidget(value, row, 1);
            ++row;
        }
        rows->setColumnStretch(0, 1);
        columnLayout->addLayout(rows);
        columnLayout->addStretch();
        statsLayout->addWidget(column, groups[g].stretch);
    }
    layout->addWidget(makeSection(makeSectionTitle(QStringLiteral("Estadísticas"), panel), statsCard, panel), 7);
    return panel;
}

// ---------------------------------------------------------------------------
// Estados y botones
// ---------------------------------------------------------------------------

void MainWindow::setState(State state) {
    state_ = state;
    const bool idleLike = (state == State::Idle || state == State::Finished);
    configCard_->setEnabled(idleLike);
    configNote_->setVisible(!idleLike);
    switch (state) {
    case State::Idle: stateLabel_->setText(stateHtml("#5F6B7B", QStringLiteral("Detenido"))); break;
    case State::Running: stateLabel_->setText(stateHtml(kGreen, QStringLiteral("En ejecución"))); break;
    case State::Paused: stateLabel_->setText(stateHtml(kAmber, QStringLiteral("En pausa"))); break;
    case State::Finished: stateLabel_->setText(stateHtml(kBlue, QStringLiteral("Finalizada"))); break;
    }

    startButton_->setEnabled(idleLike);
    pauseButton_->setEnabled(state == State::Running || state == State::Paused);
    if (state == State::Paused) {
        pauseButton_->setText(QStringLiteral("Continuar"));
        pauseButton_->setIcon(makeIcon(IconKind::Play, QColor("#F5B942")));
    } else {
        pauseButton_->setText(QStringLiteral("Pausar"));
        pauseButton_->setIcon(makeIcon(IconKind::Pause, QColor("#F5B942")));
    }
    stepButton_->setEnabled(idleLike || state == State::Paused);
    finishButton_->setEnabled(state == State::Running || state == State::Paused);
    resetButton_->setEnabled(state != State::Idle);
}

int MainWindow::intervalForSlider(int value) const {
    // 1 = 1950 ms por ciclo (lenta) ... 20 = 50 ms por ciclo (rapida)
    return 2050 - 100 * value;
}

void MainWindow::onSpeedChanged(int value) {
    const int ms = intervalForSlider(value);
    speedLabel_->setText(
        QStringLiteral("<span style=\"font-family:'Cascadia Mono','Consolas','DejaVu Sans Mono',monospace;"
                       "font-size:15px;font-weight:600;color:%1\">%2</span> "
                       "<span style='color:#8793A3;font-size:12px'>ms por ciclo</span>")
            .arg(QString::fromLatin1(kBlue))
            .arg(ms));
    timer_.setInterval(ms);  // Si esta corriendo, el cambio se aplica de inmediato
}

void MainWindow::onMemorySizeChanged() {
    const int memoryKb = memoryBox_->currentData().toInt();
    maxSizeSpin_->setMaximum(memoryKb);
    if (maxSizeSpin_->value() > memoryKb) {
        maxSizeSpin_->setValue(memoryKb);
    }
}

// ---------------------------------------------------------------------------
// Acciones (sin cambios de comportamiento)
// ---------------------------------------------------------------------------

bool MainWindow::createSimulation() {
    SimulationConfig config;
    config.algorithm = static_cast<MemoryAlgorithm>(algorithmBox_->currentData().toInt());
    config.memoryKb = memoryBox_->currentData().toInt();
    config.quantum = quantumSpin_->value();
    config.maxProcessSizeKb = maxSizeSpin_->value();
    config.maxProcessTime = maxTimeSpin_->value();

    const std::string error = validateConfig(config);
    if (!error.empty()) {
        QMessageBox::warning(this, QStringLiteral("Configuración no válida"),
                             QString::fromStdString(error));
        return false;
    }

    unsigned seed = static_cast<unsigned>(seedSpin_->value());
    if (seed == 0) {
        std::random_device device;
        seed = device() % 999999u + 1u;
    }

    sim_ = std::make_unique<Simulator>(config, seed);
    clearViews();

    appendLog({QStringLiteral("Algoritmo: %1 | Memoria: %2 KB | Cuanto del sistema: %3 | Semilla: %4")
                   .arg(QString::fromStdString(sim_->algorithmName()))
                   .arg(config.memoryKb)
                   .arg(config.quantum)
                   .arg(seed),
               QStringLiteral("Memoria inicial: %1")
                   .arg(QString::fromStdString(formatMemory(sim_->memory()))),
               QStringLiteral("Proceso listo para entrar: %1")
                   .arg(processText(sim_->pendingQueue().front())),
               QString()});
    refreshViews(nullptr);
    return true;
}

void MainWindow::onStart() {
    if (!createSimulation()) {
        return;
    }
    setState(State::Running);
    timer_.start();
}

void MainWindow::onPauseResume() {
    if (state_ == State::Running) {
        timer_.stop();
        setState(State::Paused);
    } else if (state_ == State::Paused) {
        setState(State::Running);
        timer_.start();
    }
}

void MainWindow::onStepOnce() {
    if (state_ == State::Idle || state_ == State::Finished) {
        if (!createSimulation()) {
            return;
        }
        setState(State::Paused);
    }
    advanceOneCycle();
}

void MainWindow::onFinish() {
    if (!sim_) {
        return;
    }
    timer_.stop();
    setState(State::Finished);
    showFinalStatistics();
}

void MainWindow::onReset() {
    timer_.stop();
    sim_.reset();
    clearViews();
    setState(State::Idle);
    refreshViews(nullptr);
}

void MainWindow::onTick() {
    advanceOneCycle();
}

void MainWindow::advanceOneCycle() {
    if (!sim_) {
        return;
    }
    const CycleReport report = sim_->step();
    QStringList lines;
    for (const std::string& line : formatCycle(report)) {
        lines << QString::fromStdString(line);
    }
    lines << QString();
    appendLog(lines);
    refreshViews(&report);
}

void MainWindow::showFinalStatistics() {
    QStringList lines;
    for (const std::string& line : formatStatistics(sim_->statistics())) {
        lines << QString::fromStdString(line);
    }
    QMessageBox::information(this, QStringLiteral("Estadísticas finales"), lines.join('\n'));
}

// ---------------------------------------------------------------------------
// Actualizacion de pantalla
// ---------------------------------------------------------------------------

void MainWindow::appendLog(const QStringList& lines) {
    logView_->appendPlainText(lines.join('\n'));
}

void MainWindow::clearViews() {
    logView_->clear();
    updateStatistics(nullptr);
    queueTable_->setRowCount(0);
    blockTable_->setRowCount(0);
    memoryView_->setMemory({}, 0, false);
    memoryView_->setHighlights(0, 0);
}

void MainWindow::fillBlockTable(const std::vector<MemoryEntry>& memory) {
    blockTable_->setRowCount(static_cast<int>(memory.size()));
    const QColor muted("#7F8B99");
    int row = 0;
    for (const MemoryEntry& e : memory) {
        const MemoryBlock& b = e.block;
        QList<QTableWidgetItem*> items;
        items << centered(QString::number(b.start)) << centered(QString::number(b.start + b.size - 1))
              << centered(QString::number(b.size))
              << centered(b.isFree() ? QStringLiteral("Libre") : QStringLiteral("Ocupado"));
        if (b.isFree()) {
            for (int i = 0; i < 4; ++i) {
                items << centered(QStringLiteral("—"));
            }
            for (QTableWidgetItem* item : items) {
                item->setForeground(muted);
            }
        } else {
            auto* idItem = centered(QStringLiteral("P%1").arg(b.processId));
            styleProcessCell(idItem, b.processId);
            items << idItem << centered(QString::number(b.requestedKb))
                  << centered(QString::number(b.internalWasteKb()))
                  << centered(QString::number(e.remainingTime));
        }
        for (int column = 0; column < items.size(); ++column) {
            blockTable_->setItem(row, column, items[column]);
        }
        ++row;
    }
}

void MainWindow::fillQueueTable(const std::vector<Process>& queue) {
    queueTable_->setRowCount(static_cast<int>(queue.size()));
    int row = 0;
    for (const Process& p : queue) {
        auto* turn = centered(row == 0 ? QStringLiteral("1 · sig.") : QString::number(row + 1));
        if (row == 0) {
            turn->setForeground(QColor(kBlue));
            turn->setToolTip(QStringLiteral("Siguiente en recibir el procesador"));
            QFont font = turn->font();
            font.setBold(true);
            turn->setFont(font);
        }
        queueTable_->setItem(row, 0, turn);
        auto* idItem = centered(QStringLiteral("P%1").arg(p.id));
        styleProcessCell(idItem, p.id);
        queueTable_->setItem(row, 1, idItem);
        queueTable_->setItem(row, 2, centered(QString::number(p.sizeKb)));
        queueTable_->setItem(row, 3, centered(QString::number(p.remainingTime)));
        ++row;
    }
}

void MainWindow::updateStatistics(const Statistics* stats) {
    auto setStat = [this](std::size_t index, const QString& value, const QString& unit = QString()) {
        QString html = QStringLiteral("<span style='font-size:14px;font-weight:600;color:#F1F4F8'>%1</span>").arg(value);
        if (!unit.isEmpty()) {
            html += QStringLiteral(" <span style='font-size:11px;color:#7B8797'>%1</span>").arg(unit);
        }
        statValues_[index]->setText(html);
    };
    if (!stats) {
        for (std::size_t i = 0; i < statValues_.size(); ++i) {
            setStat(i, QStringLiteral("—"));
        }
        return;
    }
    auto number = [](double value) { return QString::number(value, 'f', 2); };
    setStat(0, QString::number(stats->cycles));
    setStat(1, QString::number(stats->generatedProcesses));
    setStat(2, QString::number(stats->admittedProcesses));
    setStat(3, QString::number(stats->finishedProcesses));
    setStat(4, QString::number(stats->cpuTimeUsed));
    setStat(5, QString::number(stats->blockedCycles));
    setStat(6, number(stats->averageTurnaround), QStringLiteral("ciclos"));
    setStat(7, number(stats->averageWait), QStringLiteral("ciclos"));
    setStat(8, number(stats->averageMemoryOccupancy), QStringLiteral("%"));
    setStat(9, number(stats->peakMemoryOccupancy), QStringLiteral("%"));
    setStat(10, number(stats->averageInternalFragmentationKb), QStringLiteral("KB"));
    setStat(11, number(stats->averageExternalFragmentationKb), QStringLiteral("KB"));
}

void MainWindow::refreshViews(const CycleReport* report) {
    const QString none = QStringLiteral("—");

    if (!sim_) {
        for (QLabel* value : statusValues_) {
            value->setText(none);
        }
        memoryInfo_->setText(QStringLiteral("Tamaños y direcciones en KB"));
        entryLabel_->setText(field(QStringLiteral("Entrada"), none));
        runningLabel_->setText(field(QStringLiteral("En ejecución"), none));
        nextLabel_->setText(field(QStringLiteral("Listo para entrar"), none));
        return;
    }

    const SimulationConfig& config = sim_->config();
    const Statistics stats = sim_->statistics();
    const bool buddy = (config.algorithm == MemoryAlgorithm::Buddy);
    const QString algorithm = QString::fromStdString(sim_->algorithmName());

    statusValues_[0]->setText(QString::number(sim_->cycle()));
    statusValues_[1]->setText(algorithm);
    statusValues_[2]->setText(QStringLiteral("%1 KB").arg(config.memoryKb));
    statusValues_[3]->setText(QString::number(config.quantum));
    statusValues_[4]->setText(QString::number(stats.finishedProcesses));
    statusValues_[5]->setText(QString::number(static_cast<int>(sim_->readyQueue().size())));
    memoryInfo_->setText(QStringLiteral("<span style='color:#E8ECF1;font-size:12px;font-weight:600'>%1</span>"
                                        "&nbsp;&nbsp;&nbsp;%2 KB")
                             .arg(algorithm)
                             .arg(config.memoryKb));

    const std::vector<MemoryEntry> memory = sim_->memory();
    memoryView_->setMemory(memory, config.memoryKb, buddy);
    int servedId = 0;
    int admittedId = 0;
    if (report) {
        servedId = (report->turnExecuted && !report->finished) ? report->served.id : 0;
        admittedId = report->admitted ? report->admittedProcess.id : 0;
    }
    memoryView_->setHighlights(servedId, admittedId);
    fillBlockTable(memory);
    fillQueueTable(sim_->readyQueue());

    // Ultimo ciclo
    QString entry = none;
    QString running = none;
    if (report) {
        if (report->admitted) {
            entry = QStringLiteral("<span style='color:%1;font-weight:600'>Entró</span> %2 a memoria")
                        .arg(QString::fromLatin1(kGreen), processHtml(report->admittedProcess));
        } else if (report->blocked) {
            entry = QStringLiteral("<span style='color:%1;font-weight:600'>En espera</span> %2<br>"
                                   "<span style='color:#8793A3'>no hay hueco suficiente</span>")
                        .arg(QString::fromLatin1(kAmber), processHtml(report->blockedProcess));
        }
        if (report->turnExecuted) {
            const int remaining = report->served.remainingTime - report->timeUsed;
            QString result;
            if (report->finished) {
                result = QStringLiteral("<span style='color:%1;font-weight:600'>Terminó</span> · se descarga y libera su memoria")
                             .arg(QString::fromLatin1(kGreen));
                if (report->merges > 0) {
                    result += QStringLiteral(" (%1 fusión(es) de huecos)").arg(report->merges);
                }
            } else {
                result = QStringLiteral("quedan %1 · regresa al final de la cola").arg(remaining);
            }
            running = QStringLiteral("<span style='color:%1;font-weight:600'>%2</span> · usó %3 de cuanto %4<br>%5")
                          .arg(QString::fromLatin1(kBlue), processHtml(report->served))
                          .arg(report->timeUsed)
                          .arg(config.quantum)
                          .arg(result);
        } else {
            running = QStringLiteral("ninguno (cola vacía)");
        }
    }
    entryLabel_->setText(field(QStringLiteral("Entrada"), entry));
    runningLabel_->setText(field(QStringLiteral("En ejecución"), running));
    nextLabel_->setText(field(QStringLiteral("Listo para entrar"), processHtml(sim_->pendingQueue().front())));

    updateStatistics(&stats);
}
