#ifndef KEYBOARDQTPROXY_H
#define KEYBOARDQTPROXY_H

#include <QObject>
#include <qqml.h>
#include "../iocomponents/keyboard.h"
#include "uiproxy.h"
#include "uiproxycollection.h"

/**
 * This class intercepts keyboard events from the user so they can be
 * processed by the emulator. It also limits the keyboard keys
 * to the the AIM-65 ASCII character set.
 */
class KeyboardProxy : public QObject, public UiProxy
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(Keyboard)
    QML_UNCREATABLE("Created by C++")
    Q_PROPERTY (char pressedKey
                READ GetPressedKey
                WRITE SetPressedKey)
public:
    explicit KeyboardProxy(Keyboard *keyboard, QObject *parent = nullptr);
    ~KeyboardProxy() override;
    void RegisterProxy() override;
    char GetPressedKey() const;
    void SetPressedKey(char key);
    Keyboard* GetKeyboard() const;
public slots:
signals:
    // Emitted from SetPressedKey (GUI thread); connected to Aim65Proxy::deliverKey
    // (worker thread) via auto/queued connection.
    void keyPressed(char key);
private:
    char m_pressedKey;
    Keyboard* m_keyboard;
};

#endif /* KEYBOARDQTPROXY_H */
