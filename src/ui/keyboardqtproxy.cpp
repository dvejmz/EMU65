#include "../../include/ui/keyboardqtproxy.h"

KeyboardProxy::KeyboardProxy(Keyboard *keyboard, QObject *parent)
    : QObject(parent), UiProxy(), m_pressedKey('\0'), m_keyboard(keyboard)
{
    RegisterProxy();
}

KeyboardProxy::~KeyboardProxy()
{
}

void KeyboardProxy::RegisterProxy()
{
    UiProxyCollection::GetInstance()->InsertKeyboardProxy(this);
}

char KeyboardProxy::GetPressedKey() const
{
    return this->m_pressedKey;
}

void KeyboardProxy::SetPressedKey(char key)
{
    m_pressedKey = key;
    // Emit via queued connection to Aim65Proxy::deliverKey (worker thread).
    emit keyPressed(key);
}

Keyboard* KeyboardProxy::GetKeyboard() const
{
    return m_keyboard;
}


