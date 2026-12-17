#include "SerialExchange.h"
#ifdef __linux__
#include "HAL/Linux/common.h"
#endif

/**
 * Set the bytes to transmit and reset the reply buffer.
 *
 * @param Text - Bytes to transmit.
 */
void TSerialExchange::Begin(const String &Text)
{
    _Outgoing = Text;
    _Offset = 0;
    _Used = 0;
    _Overflow = false;
}

/** Discard up to 128 pending input bytes without waiting. */
void TSerialExchange::Drain(void)
{
    for (unsigned int Index = 0; Index < 128 && Serial.available() > 0; Index++)
    {
        Serial.read();
    }
}

/**
 * Transmit up to 64 bytes without waiting for space.
 *
 * @return True when all bytes have been transmitted.
 */
bool TSerialExchange::Write(void)
{
    for (unsigned int Index = 0; Index < 64 && _Offset < _Outgoing.length() &&
         Serial.availableForWrite() > 0; Index++)
    {
        uint8_t Byte = _Outgoing[_Offset];
        if (Serial.write(&Byte, 1) != 1)
        {
            break;
        }
        _Offset++;
    }
    return _Offset == _Outgoing.length();
}

/**
 * Read one complete reply line within the caller's byte budget.
 *
 * @param Budget - Remaining bytes to read this tick, decremented as bytes are read.
 * @return True if a complete line is available.
 */
bool TSerialExchange::ReadLine(unsigned int &Budget)
{
    bool Complete = false;
    while (!Complete && Budget > 0 && Serial.available() > 0)
    {
        int Byte = Serial.read();
        if (Byte < 0)
        {
            break;
        }
        Budget--;
        if (Byte == '\r' || Byte == '\n')
        {
            _Line[_Used] = '\0';
            _Used = 0;
            Complete = !_Overflow;
            _Overflow = false;
        }
        else if (_Used < sizeof(_Line) - 1)
        {
            _Line[_Used++] = static_cast<char>(Byte);
        }
        else
        {
            _Overflow = true;
        }
    }
    return Complete;
}

/**
 * Read the last completed reply line.
 *
 * @pre ReadLine() returned true.
 * @return Pointer to the internal line buffer. Never nullptr.
 */
const char *TSerialExchange::GetLine(void) const
{
    return _Line;
}
