#include "../../include/iocomponents/leddisplay.h"

/** LED Display Address Mappings *************************/
/**                                                     **/
/** NOTE: There are address gaps amongst DISP 2-5.      **/
/** KEY: A0-A1: Digit Select Lines. DS1-DS5: Displays.  **/
/**      CE: Chip Enable (Select). W: Write.            **/
/**      D0-D6: Data Lines. CU: Cursor.                 **/
/**                                                     **/
/** CE, W and CU are ACTIVE LOW on the bus: the monitor **/
/** builds the value in positive logic and complements  **/
/** it (EOR #$FF) before storing it in RA. Decoding     **/
/** therefore works on ~RA. See OUTDD1 at $EF7B and     **/
/** doc/hardware/led-display.md.                        **/
/**                                                     **/
/** 0xAC00 - RA: Data Register A.                       **/
/**     0: A0 | 1: A1 | 2: DS1 CE | 3: DS2 CE           **/
/**     4: DS3 CE | 5: DS4 CE | 6: DS5 CE | 7: W        **/
/** 0xAC01 - CRA: Control Register A. (Data Direction)  **/
/** 0xAC02 - RB: Register B.                            **/
/**     0: D0 | 1: D1 | 2: D2 | 3: D3                   **/
/**     4: D4 | 5: D5 | 6: D6 | 7: CU                   **/
/** 0xAC03 - CRB: Control Register B. (Data Direction)  **/
/**                                                     **/
/** The entries below are not bus addresses. They are   **/
/** this class' storage for the 20 characters, named    **/
/** after the monitor listing, which maps the positive  **/
/** logic value (CE | A1A0) onto $AC04-$AC43:           **/
/**   "CHR 00-03 ENA BY $AC04-AC07" ... and so on.      **/
/** COL is the column within the display, left to       **/
/** right; the hardware digit number is 3 - COL.        **/
/**                                                     **/
/** 0xAC04 - DISP 1 COL 0 CH 1                          **/
/** 0xAC05 - DISP 1 COL 1 CH 2                          **/
/** 0xAC06 - DISP 1 COL 2 CH 3                          **/
/** 0xAC07 - DISP 1 COL 3 CH 4                          **/
/** 0xAC08 - DISP 2 COL 0 CH 5                          **/
/** 0xAC09 - DISP 2 COL 1 CH 6                          **/
/** 0xAC0A - DISP 2 COL 2 CH 7                          **/
/** 0xAC0B - DISP 2 COL 3 CH 8                          **/
/** 0xAC10 - DISP 3 COL 0 CH 9                          **/
/** 0xAC11 - DISP 3 COL 1 CH 10                         **/
/** 0xAC12 - DISP 3 COL 2 CH 11                         **/
/** 0xAC13 - DISP 3 COL 3 CH 12                         **/
/** 0xAC20 - DISP 4 COL 0 CH 13                         **/
/** 0xAC21 - DISP 4 COL 1 CH 14                         **/
/** 0xAC22 - DISP 4 COL 2 CH 15                         **/
/** 0xAC23 - DISP 4 COL 3 CH 16                         **/
/** 0xAC40 - DISP 5 COL 0 CH 17                         **/
/** 0xAC41 - DISP 5 COL 1 CH 18                         **/
/** 0xAC42 - DISP 5 COL 2 CH 19                         **/
/** 0xAC43 - DISP 5 COL 3 CH 20                         **/
/*********************************************************/

const word LedDisplay::MIN_ADDR = 0xAC00;
const word LedDisplay::MAX_ADDR = 0xAC43;

const word LedDisplay::RA_ADDR = 0xAC00;
const word LedDisplay::RB_ADDR = 0xAC02;

const word LedDisplay::RA_W = 0x80;
const word LedDisplay::RA_DS5 = 0x40;
const word LedDisplay::RA_DS4 = 0x20;
const word LedDisplay::RA_DS3 = 0x10;
const word LedDisplay::RA_DS2 = 0x08;
const word LedDisplay::RA_DS1 = 0x04;
const word LedDisplay::RA_A1 = 0x02;
const word LedDisplay::RA_A0 = 0x01;

const word LedDisplay::RB_CU = 0x80;
const byte LedDisplay::CHARACTER_MASK = 0x7F;

const word LedDisplay::DS1_ADDR = 0xAC04;
const word LedDisplay::DS2_ADDR = 0xAC08;
const word LedDisplay::DS3_ADDR = 0xAC10;
const word LedDisplay::DS4_ADDR = 0xAC20;
const word LedDisplay::DS5_ADDR = 0xAC40;
const byte LedDisplay::DISPLAY_MASK = LedDisplay::RA_DS1 | LedDisplay::RA_DS2 | LedDisplay::RA_DS3 | LedDisplay::RA_DS4 | LedDisplay::RA_DS5; // 0x7C

const int LedDisplay::DEVICE_DIGITS = 4;

LedDisplay::LedDisplay(LedDisplayProxy *proxy)
{
    for (int i = MIN_ADDR; i <= MAX_ADDR; ++i)
    {
        this->m_registers.insert(std::make_pair(i,0));
    }

    this->SetAddressRange();

    this->m_proxy = std::shared_ptr<LedDisplayProxy>(proxy);
}

LedDisplay::LedDisplay(const byte *registers, const word minAddress, const word maxAddress)
    : IOComponent(registers, minAddress, maxAddress)
{
}

LedDisplay::LedDisplay(const word minAddress, const word maxAddress)
    : IOComponent(minAddress, maxAddress)
{
}

void LedDisplay::UpdateDebugStatus([[maybe_unused]] word address)
{
    AimInspector::GetInstance()->UpdateLedDisplayStatus(IOComponent::DumpMemory());
}

void LedDisplay::SetRegister(word address, byte value)
{
    IOComponent::SetRegister(address, value);

    // A device latches while W/ is low, and the monitor only ever drives W/ low
    // with a write to RA, once the data byte is already sitting on port B.
    if (address != RA_ADDR || !this->WriteStrobeActive())
    {
        return;
    }

    const int device = this->SelectedDevice();
    if (device < 0)
    {
        return;
    }

    if (this->CursorModeActive())
    {
        this->LatchCursor(device);
    }
    else
    {
        this->LatchCharacter(device, this->SelectedColumn());
    }
}

byte LedDisplay::ControlLines()
{
    return static_cast<byte>(~this->m_registers[RA_ADDR]);
}

bool LedDisplay::WriteStrobeActive()
{
    return (this->ControlLines() & RA_W) != 0;
}

bool LedDisplay::CursorModeActive()
{
    return (this->m_registers[RB_ADDR] & RB_CU) == 0;
}

int LedDisplay::SelectedDevice()
{
    switch (this->ControlLines() & DISPLAY_MASK)
    {
    case RA_DS1:
        return 0;
    case RA_DS2:
        return 1;
    case RA_DS3:
        return 2;
    case RA_DS4:
        return 3;
    case RA_DS5:
        return 4;
    default:
        // No CE line is low, or several are: no single device is addressed.
        return -1;
    }
}

int LedDisplay::SelectedColumn()
{
    return this->ControlLines() & (RA_A1 | RA_A0);
}

word LedDisplay::RegisterAddress(int device, int column) const
{
    const word deviceAddress[] = { DS1_ADDR, DS2_ADDR, DS3_ADDR, DS4_ADDR, DS5_ADDR };
    return deviceAddress[device] + column;
}

void LedDisplay::LatchCharacter(int device, int column)
{
    // Port B carries the character on D0-D6. Bit 7 is CU/, not data.
    const byte character = this->m_registers[RB_ADDR] & CHARACTER_MASK;

    this->m_registers[this->RegisterAddress(device, column)] = character;
    this->m_proxy->triggerDisplayDigitChanged(std::make_pair(device, column), character);
}

void LedDisplay::LatchCursor(int device)
{
    // With CU/ low the address lines are ignored and D0-D3 turn the cursor on
    // in hardware digits 0-3, which are columns 3-0 from the left.
    const byte enabledDigits = this->m_registers[RB_ADDR];
    byte enabledColumns = 0;

    for (int digit = 0; digit < DEVICE_DIGITS; ++digit)
    {
        if (enabledDigits & (1 << digit))
        {
            enabledColumns |= 1 << (DEVICE_DIGITS - 1 - digit);
        }
    }

    this->m_proxy->triggerDisplayCursorChanged(device, enabledColumns);
}
