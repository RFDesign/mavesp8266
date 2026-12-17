#include "ModemReplyParser.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define WIZARD_MODEM_OK "OK"

/**
 * Extract a board revision from a plain or labelled reply, skipping the command echo.
 *
 * @param Line - Complete modem reply. Must not be nullptr.
 * @param Revision - Receives the parsed revision on success.
 * @return True if a valid revision was stored.
 */
bool TModemReplyParser::ReadBoardRevision(const char *Line, int &Revision)
{
    bool Accepted = false;
    if (strstr(Line, WIZARD_BOARD_QUERY) == nullptr)
    {
        const char *Number = Line + strcspn(Line, "0123456789");
        if (*Number != '\0' && (Number == Line || Number[-1] != '-'))
        {
            long Value = strtol(Number, nullptr, 10);
            if (Value < INT_MAX)
            {
                Revision = static_cast<int>(Value);
                Accepted = true;
            }
        }
    }
    return Accepted;
}

/**
 * Match a modem line against the expected reply type.
 *
 * @param Line - Complete modem reply. Must not be nullptr.
 * @param Expected - Type of reply required by the current command.
 * @param Revision - Receives the board revision when a revision reply is accepted.
 * @return True when the line satisfies the expected reply.
 */
bool TModemReplyParser::Accept(const char *Line, TReplyType Expected, int &Revision)
{
    bool Accepted;
    if (Expected == TReplyType::MODEM_IDENTIFICATION)
    {
        Accepted = strstr(Line, "RFD SiK") || strstr(Line, "RFD900X2");
    }
    else if (Expected == TReplyType::BOARD_REVISION)
    {
        Accepted = ReadBoardRevision(Line, Revision);
    }
    else
    {
        Accepted = strcmp(Line, WIZARD_MODEM_OK) == 0;
    }
    return Accepted;
}
