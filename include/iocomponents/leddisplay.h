#ifndef LEDDISPLAY_H
#define LEDDISPLAY_H

#include <map>
#include "iocomponent.h"
#include "../ui/leddisplayqtproxy.h"

/**
 * Five DL-1416A four-digit displays driven by the R6520 PIA at 0xAC00.
 * The protocol is transcribed in doc/hardware/led-display.md; the registers
 * above 0xAC03 are not real addresses but the per-digit storage named by the
 * monitor listing ("CHR 00-03 ENA BY $AC04-AC07").
 */
class LedDisplay : public IOComponent
{
public:
    LedDisplay(LedDisplayProxy *proxy);
    LedDisplay(const byte *registers, const word minAddress, const word maxAddress);
    LedDisplay(const word minAddress, const word maxAddress);
    void SetRegister(word address, byte value) override;
    void UpdateDebugStatus(word address) override;

private:
    // LED display address bounds: 0xAC00-0xAC43.
    static const word MIN_ADDR;
    static  const word MAX_ADDR;

    static const word RA_ADDR;
    static const word RB_ADDR;

    // Port A bit masks, in positive logic. W/, CE1/-CE5/ are active low on the
    // bus, so these are matched against the complement of the stored register.
    static const word RA_W;
    static const word RA_DS5;
    static const word RA_DS4;
    static const word RA_DS3;
    static const word RA_DS2;
    static const word RA_DS1;
    static const word RA_A1;
    static const word RA_A0;

    // Port B. D0-D6 are plain data; only CU/ is active low.
    static const word RB_CU;
    static const byte CHARACTER_MASK;

    static const word DS1_ADDR;
    static const word DS2_ADDR;
    static const word DS3_ADDR;
    static const word DS4_ADDR;
    static const word DS5_ADDR;
    static const byte DISPLAY_MASK;

    static const int DEVICE_DIGITS;

    std::shared_ptr<LedDisplayProxy> m_proxy;

    DISALLOW_COPY_AND_ASSIGN(LedDisplay);

    /**
     * Port A in positive logic, which is the value the monitor computes before
     * its EOR #$FF. A set bit here means the corresponding line is asserted.
     */
    byte ControlLines();

    /**
     * True while W/ is low, which is when the addressed device latches.
     */
    bool WriteStrobeActive();

    /**
     * True while CU/ is low. The write then loads the cursor overlay instead of
     * a character, and the address lines are ignored.
     */
    bool CursorModeActive();

    /**
     * Device whose CE/ line is low.
     * @return 0-4 for DS1-DS5, or -1 if no device, or more than one, is selected.
     */
    int SelectedDevice();

    /**
     * Digit addressed by A0/A1, counted left to right within the device. The
     * hardware numbers the same digit 3 - column, digit 0 being the rightmost.
     */
    int SelectedColumn();

    /**
     * Storage address of one digit.
     */
    word RegisterAddress(int device, int column) const;

    /**
     * Stores the character on D0-D6 in the addressed digit and shows it.
     */
    void LatchCharacter(int device, int column);

    /**
     * Applies the cursor overlay carried by D0-D3 to a device. The stored
     * characters are left untouched: the cursor is removed by clearing the bits.
     */
    void LatchCursor(int device);
};

#endif /* LEDDISPLAY_H */
