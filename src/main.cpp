#include <QObject>
#include <QThread>
#include <QtGui/QGuiApplication>
#include <QQmlApplicationEngine>
#include "../include/aim65.h"
#include "../include/ui/uiproxycollection.h"
#include "../include/debug/aiminspector.h"
#include "../include/ui/aim65proxy.h"
#include "../include/ui/keyboardqtproxy.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    // Needed by the QML Settings type to locate its persistent store.
    app.setOrganizationName("EMU65");
    app.setApplicationName("EMU65");

    // Create AimInspector in the GUI thread before the CPU thread starts.
    // If the first call happened from the worker thread, QML would refuse to
    // connect to its signals ("Illegal attempt to connect … different thread").
    AimInspector::GetInstance();

    UiProxyCollection* proxyCollection = UiProxyCollection::GetInstance();
    Aim65Proxy* aim65Proxy = new Aim65Proxy(Aim65::GetInstance());

    QThread aimThread;
    aim65Proxy->moveToThread(&aimThread);

    // Start() runs in the worker thread when the thread's event loop starts.
    QObject::connect(&aimThread, &QThread::started, aim65Proxy, &Aim65Proxy::Start);
    // Stop() runs in the worker thread (queued), stops the timer and calls quit().
    QObject::connect(&app, &QCoreApplication::aboutToQuit, aim65Proxy, &Aim65Proxy::Stop);

    // Key presses: GUI thread emits keyPressed, worker thread calls deliverKey.
    // Auto connection resolves to QueuedConnection across thread boundaries.
    KeyboardProxy* keyboardProxy = proxyCollection->GetKeyboardProxy();
    QObject::connect(keyboardProxy, &KeyboardProxy::keyPressed,
                     aim65Proxy,    &Aim65Proxy::deliverKey);

    aimThread.start();

    // Singleton instances must be set before loadFromModule() so that initial
    // bindings evaluate against real objects, not undefined.
    // A single engine loads both windows.
    QQmlApplicationEngine engine;
    engine.setExternalSingletonInstance("EMU65", "AimInspector", AimInspector::GetInstance());
    engine.setExternalSingletonInstance("EMU65", "Aim65",        proxyCollection->GetAim65Proxy());
    engine.setExternalSingletonInstance("EMU65", "Keyboard",     keyboardProxy);
    engine.setExternalSingletonInstance("EMU65", "LedDisplay",   proxyCollection->GetLedDisplayProxy());
    // Only the main window is loaded here. The debugger window is instantiated
    // inside Main.qml and shown on request from its Window > Debugger menu.
    engine.loadFromModule("EMU65", "Main");

    int ret = app.exec();

    // aboutToQuit was fired before app.exec() returned; Stop() was queued to
    // the worker thread, which called thread()->quit().  Wait for it to finish
    // cleanly before destroying stack objects.
    aimThread.wait();
    delete aim65Proxy;

    return ret;
}
