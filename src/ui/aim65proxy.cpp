#include "../../include/ui/aim65proxy.h"
#include <QMetaObject>
#include <QThread>
#include "../../include/M6502/cpu.h"
#include "../../include/iocomponents/keyboard.h"

Aim65Proxy::Aim65Proxy(Aim65 *aim65, QObject *parent)
    : QObject(parent), UiProxy(), m_aim65(aim65), m_timer(new QTimer(this)), m_keyboard(nullptr)
{
    m_aim65->Initialise();
    // The keyboard proxy was created during Initialise(); retrieve its Keyboard*.
    if (auto* kbProxy = UiProxyCollection::GetInstance()->GetKeyboardProxy())
        m_keyboard = kbProxy->GetKeyboard();
    QObject::connect(m_timer, &QTimer::timeout, this, &Aim65Proxy::runSlice);
    RegisterProxy();
}

Aim65Proxy::~Aim65Proxy()
{
}

void Aim65Proxy::RegisterProxy()
{
    UiProxyCollection::GetInstance()->InsertAim65Proxy(this);
}

void Aim65Proxy::Start()
{
    // Runs in worker thread (connected to QThread::started).
    Cpu::GetInstance()->Run();  // sets m_halt=false, calls Reset6502
    m_timer->start(0);          // fire as fast as the event loop allows
}

void Aim65Proxy::Stop()
{
    // Runs in worker thread (queued from app::aboutToQuit).
    m_timer->stop();
    Cpu::GetInstance()->Halt();
    thread()->quit();
}

void Aim65Proxy::Reset()
{
    // Runs in worker thread (queued from SetResetButton).
    Cpu::GetInstance()->Reset();
    if (!m_timer->isActive())
        m_timer->start(0);
}

void Aim65Proxy::runSlice()
{
    // Runs in worker thread on each timer tick. Unmapped accesses now return
    // 0xFF (see IOBus::Read) instead of throwing, so the slice no longer needs
    // to guard against UnmappedMemoryException.
    Cpu::GetInstance()->ExecuteOpcode(SLICE_CYCLES);
}

void Aim65Proxy::SetResetButton(bool newState)
{
    // This runs in the GUI thread (Q_PROPERTY setter called from QML).
    // Dispatch to the worker thread to avoid touching CPU state from the GUI.
    if (newState)
        QMetaObject::invokeMethod(this, &Aim65Proxy::Reset, Qt::QueuedConnection);
    else
        QMetaObject::invokeMethod(this, &Aim65Proxy::Stop, Qt::QueuedConnection);
    m_aim65->SetPowerSwitch(newState);
}

bool Aim65Proxy::GetResetButton() const
{
    return true;
}

void Aim65Proxy::deliverKey(char key)
{
    // Runs in worker thread (queued from KeyboardProxy::keyPressed signal).
    if (m_keyboard)
        m_keyboard->onKeyPressed(key);
}
