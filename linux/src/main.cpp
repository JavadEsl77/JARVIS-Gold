#include "linux_window_integration.hpp"
#include "market_controller.hpp"

#include <QGuiApplication>
#include <QIcon>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QTimer>
#include <QWindow>

int main(int argc, char* argv[])
{
#if defined(Q_OS_LINUX)
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "xcb");
#endif
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("J.A.R.V.I.S Gold"));
    app.setOrganizationName(QStringLiteral("JavadEsl77"));
    app.setOrganizationDomain(QStringLiteral("github.com/JavadEsl77"));
    app.setDesktopFileName(QStringLiteral("io.github.JavadEsl77.JARVISGold"));
    app.setWindowIcon(QIcon(QStringLiteral(":/assets/jarvis-logo-transparent.png")));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    MarketController controller;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("marketController"), &controller);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule(QStringLiteral("JarvisGold.Linux"), QStringLiteral("Main"));

    QWindow* mainWindow = nullptr;
    if (!engine.rootObjects().isEmpty()) {
        if (auto* window = qobject_cast<QWindow*>(engine.rootObjects().constFirst())) {
            mainWindow = window;
            LinuxWindowIntegration::apply(window);
            window->show();
            LinuxWindowIntegration::maintain(window);
        }
    }

    QTimer zOrderTimer;
    zOrderTimer.setInterval(2500);
    QObject::connect(&zOrderTimer, &QTimer::timeout, &app, [mainWindow] {
        LinuxWindowIntegration::maintain(mainWindow);
    });
    zOrderTimer.start();

    const QString screenshotPath = qEnvironmentVariable("JARVIS_SCREENSHOT_PATH");
    if (!screenshotPath.isEmpty() && mainWindow) {
        QTimer::singleShot(4500, &app, [mainWindow, screenshotPath] {
            if (auto* quickWindow = qobject_cast<QQuickWindow*>(mainWindow))
                quickWindow->grabWindow().save(screenshotPath);
            QCoreApplication::quit();
        });
    }
    return app.exec();
}


