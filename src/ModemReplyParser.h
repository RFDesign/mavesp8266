#ifndef MODEM_REPLY_PARSER_H
#define MODEM_REPLY_PARSER_H

#include "CommandQueue.h"

#define WIZARD_BOARD_QUERY "RTI4?"

/** Interprets complete modem reply lines independently of serial I/O. */
class TModemReplyParser
{
public:
    static bool Accept(const char *Line, TReplyType Expected, int &Revision);

private:
    static bool ReadBoardRevision(const char *Line, int &Revision);
};

#endif
