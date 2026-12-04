#ifndef LEDDISPLAYQTPROXY_H
#define LEDDISPLAYQTPROXY_H

#include <QObject>
#include <qqml.h>
#include <vector>
#include "../globals.h"
#include "../ui/uiproxy.h"
#include "../ui/uiproxycollection.h"

/**
 * Obtains ASCII characters and lays them out in a panel of 'm' displays with 'n' chars per display.
 */
class LedDisplayProxy : public QObject, public UiProxy
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(LedDisplay)
    QML_UNCREATABLE("Created by C++")
public:
    /**
     * @param numDisplays Number of displays the panel contains.
     * @param numDisplayChars Number of chars a single display can contain.
     */
    explicit LedDisplayProxy(int numDisplays, int numDisplayChars, QObject *parent = nullptr);
    ~LedDisplayProxy() override;
    /**
     * Called from LedDisplay to notify a digit in the display changed so
     * the GUI LED mapped digit must be refreshed.
     */
    Q_INVOKABLE QString GetLedDisplay();
    void RegisterProxy() override;
    void triggerDisplayDigitChanged(std::pair<int,int> displayDigitPair, byte data);
    /**
     * Sets the cursor overlay of one display. Bit n of \a columnMask lights the
     * cursor in column n, counted from the left. The stored characters are not
     * modified: clearing a bit brings the character back, as the hardware does.
     * @param display Position of the display in the panel.
     * @param columnMask One bit per column of the display.
     */
    void triggerDisplayCursorChanged(int display, byte columnMask);
public slots:
signals:
    /**
     * Emitted with a snapshot of the current display text.
     * Carrying the value avoids a data race: the worker captures the string at
     * emit time; QML uses the parameter directly without calling GetLedDisplay().
     */
    void displayDigitChanged(const QString& text);
private:
    /**
     * Character shown where the cursor is lit. The hardware turns all 16
     * segments on; the User's Guide writes it as (*) in Table 7-5.
     */
    static const char CURSOR_CHAR;
    /**
     * Bounds of the displayable figure set (User's Guide, Table 7-6).
     */
    static const byte FIRST_FIGURE;
    static const byte LAST_FIGURE;

    std::vector< std::vector<byte> > m_ledDisplays;
    std::vector<byte> m_ledCursors;
    int m_numDisplays;
    int m_numDisplayChars;

    /**
     * Set the character that is displayed in one of the positions of the display.
     * @param displayDigitPair Pair indicating the display and specific char where the character is to be loaded.
     * @param data Byte representation of the ASCII character to load.
     */
    void SetLedDisplayChar(std::pair<int,int> displayDigitPair, byte data);
};

#endif /* LEDDISPLAYQTPROXY_H */
