#include "../../include/ui/aim65controller.h"

Aim65Controller::Aim65Controller(Aim65Proxy* aim65Proxy, QObject *parent)
    : QObject(parent),
      m_aimThread(new QThread),
      m_aim65Proxy(aim65Proxy)
{
    m_aim65Proxy->moveToThread(m_aimThread.get());
    QObject::connect(m_aimThread.get(), &QThread::started, m_aim65Proxy.get(), &Aim65Proxy::Start);
}

void Aim65Controller::Start()
{
    m_aimThread->start();
}
