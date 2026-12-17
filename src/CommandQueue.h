#ifndef WIZARD_COMMAND_QUEUE_H
#define WIZARD_COMMAND_QUEUE_H

#include <Arduino.h>

enum class TReplyType : char
{
    /** Wait for an OK acknowledgement. */
    ACKNOWLEDGEMENT,
    /** Wait for a modem identification line. */
    MODEM_IDENTIFICATION,
    /** Wait for the remote board revision. */
    BOARD_REVISION,
    /** Wait for OK on hardware that supports frame length changes. */
    FRAME_LENGTH_ACKNOWLEDGEMENT,
    /** Send the reboot command and wait for it to take effect. */
    REBOOT
};


struct TCommand
{
    /** Serial command including its terminator. */
    String Text;
    /** Progress label associated with the command. */
    const char *Stage;
    /** Expected reply type. */
    TReplyType ExpectedReply;
};

/** Owns the command list and its current position. */
class TCommandQueue
{
public:
    bool Add(const String &Text, const char *Label, TReplyType ExpectedReply);
    void Clear(void);
    bool HasCurrent(void) const;
    const TCommand &Current(void) const;
    void Advance(int Revision);

private:
    /** Commands staged for the current save. */
    TCommand _Commands[24];
    /** Number of commands queued. */
    unsigned int _Count = 0;
    /** Index of the current command. */
    unsigned int _Index = 0;
};

#endif
