#ifndef WIZARD_SERIAL_EXCHANGE_H
#define WIZARD_SERIAL_EXCHANGE_H

#include <Arduino.h>

/** Performs bounded serial transfers and assembles reply lines. */
class TSerialExchange
{
public:
    void Begin(const String &Text);
    static void Drain(void);
    bool Write(void);
    bool ReadLine(unsigned int &Budget);
    const char *GetLine(void) const;

private:
    /** Bytes waiting to be sent. */
    String _Outgoing;
    /** Number of bytes sent. */
    unsigned int _Offset = 0;
    /** Number of bytes in the reply buffer. */
    unsigned int _Used = 0;
    /** Whether the reply overflowed the buffer. */
    bool _Overflow = false;
    /** Buffered reply line. */
    char _Line[128];
};

#endif
