#include "../../include/ui/leddisplayqtproxy.h"

const char LedDisplayProxy::CURSOR_CHAR = '*';
const byte LedDisplayProxy::FIRST_FIGURE = 0x20;
const byte LedDisplayProxy::LAST_FIGURE = 0x5F;

LedDisplayProxy::LedDisplayProxy(int numDisplays, int numDisplayChars, QObject *parent)
    : QObject(parent), m_numDisplays(numDisplays), m_numDisplayChars(numDisplayChars)
{
    for (int i = 0; i < this->m_numDisplays; ++i)
    {
        std::vector<byte> display;
        for (int j = 0; j < this->m_numDisplayChars; ++j)
        {
            display.push_back(' ');
        }

        this->m_ledDisplays.push_back(display);
        this->m_ledCursors.push_back(0);
        display.clear();
    }

    this->RegisterProxy();
}

LedDisplayProxy::~LedDisplayProxy()
{
}

void LedDisplayProxy::RegisterProxy()
{
    UiProxyCollection::GetInstance()->InsertLedDisplayProxy(this);
}

QString LedDisplayProxy::GetLedDisplay()
{
    std::string holder = "";

    for (int display = 0; display < this->m_numDisplays; ++display)
    {
        for (int column = 0; column < this->m_numDisplayChars; ++column)
        {
            if (this->m_ledCursors[display] & (1 << column))
            {
                holder += CURSOR_CHAR;
            }
            else
            {
                holder += this->m_ledDisplays[display][column];
            }
        }
    }

    return QString::fromStdString(holder);
}

void LedDisplayProxy::SetLedDisplayChar(std::pair<int,int> displayDigitPair, byte data)
{
    // The device has no figure for anything outside the set, so it cannot be
    // shown. A blank is closer to that than an arbitrary stand-in character.
    const byte figure = (data >= FIRST_FIGURE && data <= LAST_FIGURE) ? data : ' ';

    this->m_ledDisplays[std::get<0>(displayDigitPair)][std::get<1>(displayDigitPair)] = figure;
}

void LedDisplayProxy::triggerDisplayDigitChanged(std::pair<int,int> displayDigitPair, byte data)
{
    const int display = std::get<0>(displayDigitPair);
    const int column = std::get<1>(displayDigitPair);

    if (display < 0 || display >= this->m_numDisplays
        || column < 0 || column >= this->m_numDisplayChars)
    {
        return;
    }

    this->SetLedDisplayChar(displayDigitPair, data);
    emit displayDigitChanged(GetLedDisplay());
}

void LedDisplayProxy::triggerDisplayCursorChanged(int display, byte columnMask)
{
    if (display < 0 || display >= this->m_numDisplays)
    {
        return;
    }

    this->m_ledCursors[display] = columnMask;
    emit displayDigitChanged(GetLedDisplay());
}
