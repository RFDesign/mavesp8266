#include "CommandQueue.h"

/**
 * Append a command if the queue has room.
 *
 * @param Text - Command bytes including their terminator.
 * @param Label - Progress label. Must not be nullptr.
 * @param ExpectedReply - Reply required to complete the command.
 * @return True if the command was queued.
 */
bool TCommandQueue::Add(const String &Text, const char *Label, TReplyType ExpectedReply)
{
    bool HasRoom = _Count < sizeof(_Commands) / sizeof(_Commands[0]);
    if (HasRoom)
    {
        _Commands[_Count++] = {Text, Label, ExpectedReply};
    }
    return HasRoom;
}

/** Release queued command strings and reset the cursor. */
void TCommandQueue::Clear(void)
{
    for (unsigned int Index = 0; Index < _Count; Index++)
    {
        _Commands[Index].Text = String();
    }
    _Count = 0;
    _Index = 0;
}

/**
 * Check whether a command remains.
 *
 * @return True if the cursor refers to a queued command.
 */
bool TCommandQueue::HasCurrent(void) const
{
    return _Index < _Count;
}

/**
 * Read the current command.
 *
 * @pre HasCurrent() is true.
 * @return Command at the cursor.
 */
const TCommand &TCommandQueue::Current(void) const
{
    return _Commands[_Index];
}

/**
 * Advance the cursor past commands unsupported by the remote modem.
 *
 * @param Revision - Remote modem board revision.
 */
void TCommandQueue::Advance(int Revision)
{
    _Index++;
    while (HasCurrent() && Revision < 10 &&
           Current().ExpectedReply == TReplyType::FRAME_LENGTH_ACKNOWLEDGEMENT)
    {
        _Index++;
    }
}
