#ifndef UIPROXYCOLLECTION_H
#define UIPROXYCOLLECTION_H

#include "../globals.h"

class LedDisplayProxy;
class KeyboardProxy;
class Aim65Proxy;

// Non-owning registry: lifetime of the proxies is managed by their creators.
class UiProxyCollection
{
public:
  static UiProxyCollection* GetInstance();
  LedDisplayProxy* GetLedDisplayProxy();
  KeyboardProxy* GetKeyboardProxy();
  Aim65Proxy* GetAim65Proxy();
  void InsertLedDisplayProxy(LedDisplayProxy* proxy);
  void InsertKeyboardProxy(KeyboardProxy* proxy);
  void InsertAim65Proxy(Aim65Proxy* proxy);
private:
  static UiProxyCollection *m_instance;

  LedDisplayProxy* m_ledProxy = nullptr;
  KeyboardProxy*   m_keyboardProxy = nullptr;
  Aim65Proxy*      m_aim65Proxy = nullptr;

  UiProxyCollection();
  ~UiProxyCollection();

  DISALLOW_COPY_AND_ASSIGN(UiProxyCollection);
};

#endif /* UIPROXYCOLLECTION_H */
