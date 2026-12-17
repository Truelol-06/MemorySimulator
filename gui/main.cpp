#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QStyleHints>

#include "MainWindow.h"

namespace {

// Paleta oscura para el estilo Fusion (controles de formulario, popups, dialogos).
void applyDarkTheme(QApplication& app) {
    app.setStyle("Fusion");

    QPalette palette;
    const QColor window("#262F3A");  // Fusion deriva de este color los contornos de los controles
    const QColor base("#0F1318");
    const QColor surface("#1D242D");
    const QColor text("#F1F4F8");
    const QColor muted("#5C6B80");

    palette.setColor(QPalette::Window, window);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, base);
    palette.setColor(QPalette::AlternateBase, QColor("#151A20"));
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Button, surface);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::BrightText, QColor("#FFFFFF"));
    palette.setColor(QPalette::ToolTipBase, surface);
    palette.setColor(QPalette::ToolTipText, text);
    palette.setColor(QPalette::PlaceholderText, QColor("#8E9AAA"));
    palette.setColor(QPalette::Highlight, QColor("#2563EB"));
    palette.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
    palette.setColor(QPalette::Link, QColor("#60A5FA"));
    for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        palette.setColor(QPalette::Disabled, role, muted);
    }
    app.setPalette(palette);
}

}  // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    applyDarkTheme(app);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    // Barra de titulo oscura en Windows 11.
    app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);
#endif

    // Tipografia: la primera disponible de la lista.
    QFont font;
    font.setFamilies({QStringLiteral("Segoe UI"), QStringLiteral("Inter"), QStringLiteral("Aptos")});
    font.setPointSizeF(10.0);
    app.setFont(font);

    MainWindow window;
    window.show();

    return app.exec();
}
