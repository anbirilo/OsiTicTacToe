#include "mainwindow.h"
#include "theme.h"

#include <QApplication>
#include <QDebug>
#include <QFont>
#include <QIcon>
#include <QLinearGradient>
#include <QPainter>
#include <QPixmap>
#include <QStringList>
#include <QTimer>

namespace {

QIcon makeAppIcon()
{
    QPixmap pixmap(256, 256);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QLinearGradient gradient(0, 0, 256, 256);
    gradient.setColorAt(0.0, QColor(0x2f, 0x6f, 0xed));
    gradient.setColorAt(1.0, QColor(0x1e, 0x3a, 0x8a));
    painter.setPen(Qt::NoPen);
    painter.setBrush(gradient);
    painter.drawRoundedRect(QRectF(8, 8, 240, 240), 56, 56);

    QPen crossPen(QColor(0xe0, 0xf2, 0xfe));
    crossPen.setWidthF(28);
    crossPen.setCapStyle(Qt::RoundCap);
    painter.setPen(crossPen);
    painter.drawLine(QPointF(62, 62), QPointF(128, 128));
    painter.drawLine(QPointF(128, 62), QPointF(62, 128));

    QPen circlePen(QColor(0xfb, 0xbf, 0x24));
    circlePen.setWidthF(24);
    painter.setPen(circlePen);
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QRectF(136, 136, 64, 64));

    return QIcon(pixmap);
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("OsiTicTacToe"));
    QApplication::setApplicationDisplayName(QStringLiteral("Крестики-нолики онлайн"));
    QApplication::setOrganizationName(QStringLiteral("OSI"));
    QApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    QFont font;
    font.setFamilies({QStringLiteral("Segoe UI"), QStringLiteral("Noto Sans"),
                      QStringLiteral("DejaVu Sans"), QStringLiteral("Arial")});
    font.setPointSizeF(10.5);
    application.setFont(font);

    application.setStyleSheet(theme::styleSheet());
    application.setWindowIcon(makeAppIcon());

    MainWindow window;
    window.show();

    // Development helper: tttclient --screenshot path.png
    const QStringList arguments = application.arguments();
    const int screenshotIndex = arguments.indexOf(QStringLiteral("--screenshot"));
    if (screenshotIndex >= 0 && screenshotIndex + 1 < arguments.size()) {
        const QString path = arguments.at(screenshotIndex + 1);
        QTimer::singleShot(1800, &application, [&window, path] {
            const bool saved = window.grab().save(path);
            qInfo().noquote() << (saved ? "Screenshot saved to" : "Failed to save screenshot")
                              << path;
            QCoreApplication::quit();
        });
    }

    return application.exec();
}
