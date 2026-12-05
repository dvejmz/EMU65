#ifndef AIM65PROXY_H
#define AIM65PROXY_H

#include <QObject>
#include <QTimer>
#include <qqml.h>
#include "../aim65.h"
#include "uiproxy.h"
#include "uiproxycollection.h"

class Aim65;
class Keyboard;

/**
 * QObject proxy for the AIM-65 machine. Lives in the emulator worker thread.
 * Drives CPU execution via a zero-interval QTimer (timed slices via Exec6502).
 * GUI commands (reset, key press) are delivered as queued signals so they
 * always execute in the worker thread.
 */
class Aim65Proxy : public QObject, public UiProxy
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(Aim65)
    QML_UNCREATABLE("Created by C++")
    Q_PROPERTY(bool resetButton
               READ GetResetButton
               WRITE SetResetButton)

public:
    explicit Aim65Proxy(Aim65 *aim65, QObject *parent = nullptr);
    ~Aim65Proxy() override;
    void RegisterProxy() override;
    bool GetResetButton() const;

public slots:
    // Called from QThread::started (runs in worker thread).
    void Start();
    // Called via queued connection from app::aboutToQuit (runs in worker thread).
    void Stop();
    // Called via queued invocation from SetResetButton (runs in worker thread).
    void Reset();
    // Called from KeyboardProxy::keyPressed signal (runs in worker thread).
    void deliverKey(char key);
    // Q_PROPERTY setter — runs in GUI thread; dispatches to worker via invokeMethod.
    void SetResetButton(bool newState);

signals:

private slots:
    void runSlice();

private:
    // CPU cycles executed per timer tick. At 1 MHz this is ~50 ms of emulated time.
    static constexpr int SLICE_CYCLES = 50000;

    Aim65*    m_aim65;
    QTimer*   m_timer;
    Keyboard* m_keyboard;
};

#endif /* AIM65PROXY_H */
