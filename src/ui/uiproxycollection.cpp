#include "../../include/ui/uiproxycollection.h"

UiProxyCollection* UiProxyCollection::m_instance = nullptr;

UiProxyCollection::UiProxyCollection()
{
}

UiProxyCollection::~UiProxyCollection()
{
}

UiProxyCollection* UiProxyCollection::GetInstance()
{
    if (UiProxyCollection::m_instance == nullptr)
    {
        UiProxyCollection::m_instance = new UiProxyCollection();
    }

    return UiProxyCollection::m_instance;
}

void UiProxyCollection::InsertLedDisplayProxy(LedDisplayProxy* proxy)
{
    m_ledProxy = proxy;
}

void UiProxyCollection::InsertKeyboardProxy(KeyboardProxy* proxy)
{
    m_keyboardProxy = proxy;
}

void UiProxyCollection::InsertAim65Proxy(Aim65Proxy* proxy)
{
    m_aim65Proxy = proxy;
}

LedDisplayProxy* UiProxyCollection::GetLedDisplayProxy()
{
    return m_ledProxy;
}

KeyboardProxy* UiProxyCollection::GetKeyboardProxy()
{
    return m_keyboardProxy;
}

Aim65Proxy* UiProxyCollection::GetAim65Proxy()
{
    return m_aim65Proxy;
}
