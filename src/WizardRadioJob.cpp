#include "WizardRadioJob.h"

#include <FS.h>
#include "mavesp8266_httpd.h"
#include "ModemReplyParser.h"

/**
 * Initialize the job and queue validated settings. A capacity error leaves
 * the job inactive and available for status polling.
 * @param RequestID - Browser-generated request ID.
 * @param NetID - Network ID in decimal.
 * @param Encryption - Radio encryption mode, 0 or 1.
 * @param EncryptionKey - Encryption key when enabled.
 * @param Mode - Selected passthrough mode.
 * @param Failsafe - Whether to enable failsafe on link loss.
 */
void TWizardRadioJob::Start(String RequestID, String NetID, String Encryption, String EncryptionKey,
           TPPMSBUSPassThruOption Mode, bool Failsafe)
{
    _Id = RequestID;
    _Result = WIZARD_EMPTY_TEXT;
    _Key = Encryption == WIZARD_SETTING_ON ? EncryptionKey : String(WIZARD_EMPTY_TEXT);
    _Attempts = 0;
    _EntryAttempts = 0;
    _Revision = 0;
    _RemoteReboot = false;
    if (_Plan.Build(NetID, Encryption, _Key, Mode, Failsafe))
    {
        _Active = true;
        PrepareCommand();
    }
    else
    {
        _Result = "FAILED: Wizard modem command queue is full.";
        Finish();
    }
}

/**
 * Check the current deadline using wrap-safe subtraction.
 * @return True when the deadline has elapsed.
 */
bool TWizardRadioJob::DeadlinePassed(void) const
{
    return static_cast<int32_t>(millis() - _Deadline) >= 0;
}

/**
 * Schedule the current command after the serial input drain interval.
 */
void TWizardRadioJob::PrepareCommand(void)
{
    _Escaping = false;
    _Stage = _Plan.GetQueue().Current().Stage;
    _CurrentPhase = QUIET;
    _Deadline = millis() + 75;
}

/**
 * Schedule a bounded serial write.
 * @param Text - Bytes to send.
 * @param Next - State that will send the bytes.
 */
void TWizardRadioJob::BeginWrite(const String &Text, TPhase Next)
{
    _SerialExchange.Begin(Text);
    _CurrentPhase = Next;
    _Deadline = millis() + 1500;
}

/**
 * Clear the command buffers and release the UART.
 */
void TWizardRadioJob::Finish(void)
{
    _Plan.GetQueue().Clear();
    _SerialExchange.Begin(WIZARD_EMPTY_TEXT);
    _Key = WIZARD_EMPTY_TEXT;
    _Active = false;
}

/**
 * Record the failed stage and schedule exit from command mode.
 */
void TWizardRadioJob::Fail(void)
{
    _Result = String("FAILED: ") + _Stage;
    if (_RemoteReboot)
    {
        _Result += ". Remote reboot was requested. Verify both radios before retrying.";
    }
    BeginWrite("\r\nATO\r\n", CLEANUP);
}

/**
 * Skip unsupported frame length commands and advance or complete the save.
 */
void TWizardRadioJob::Advance(void)
{
    _Attempts = 0;
    _Plan.GetQueue().Advance(_Revision);
    if (_Plan.GetQueue().HasCurrent())
    {
        PrepareCommand();
    }
    else
    {
        CompleteSave();
    }
}

/** Cache the applied key and publish the successful save result. */
void TWizardRadioJob::CompleteSave(void)
{
    if (_Key.length())
    {
        File KeyFile = SPIFFS.open(RFD_ENC_KEY, "w");
        if (KeyFile)
        {
            KeyFile.println(_Key);
            KeyFile.close();
        }
    }
    _Result = "SUCCESS settings saved to both radios.";
    Finish();
}


/** Drain pending bytes and advance when the guard or reboot timer expires. */
void TWizardRadioJob::TickWaiting(void)
{
    _SerialExchange.Drain();
    if (DeadlinePassed())
    {
        if (_CurrentPhase == REBOOT)
        {
            Advance();
        }
        else
        {
            BeginWrite(_CurrentPhase == GUARD ? String("+++") : _Plan.GetQueue().Current().Text, SEND);
        }
    }
}

/** Wait for a reply or allow a reboot command time to take effect. */
void TWizardRadioJob::CompleteWrite(void)
{
    if (_Plan.GetQueue().Current().ExpectedReply == TReplyType::REBOOT)
    {
        if (strncmp(_Plan.GetQueue().Current().Text.c_str(), WIZARD_REMOTE_PREFIX,
                    sizeof(WIZARD_REMOTE_PREFIX) - 1) == 0)
        {
            _RemoteReboot = true;
        }
        _CurrentPhase = REBOOT;
        _Deadline = millis() + 250;
    }
    else
    {
        _CurrentPhase = REPLY;
        _Deadline = millis() + (_Escaping ? 1500 : 1000);
    }
}

/** Write up to 64 bytes, respecting UART capacity and the write deadline. */
void TWizardRadioJob::TickWriting(void)
{
    bool Written = _SerialExchange.Write();
    if (_CurrentPhase == CLEANUP)
    {
        if (Written || DeadlinePassed())
        {
            Finish();
        }
    }
    else if (Written)
    {
        CompleteWrite();
    }
    else if (DeadlinePassed())
    {
        Fail();
    }
}

/**
 * Check a complete line against the current command or escape response.
 *
 * @return True if the line completes the current exchange.
 */
bool TWizardRadioJob::AcceptReplyLine(void)
{
    TReplyType Expected = _Escaping ? TReplyType::ACKNOWLEDGEMENT :
        _Plan.GetQueue().Current().ExpectedReply;
    return TModemReplyParser::Accept(_SerialExchange.GetLine(), Expected, _Revision);
}

/** Retry command-mode entry or a timed-out command within its retry budget. */
void TWizardRadioJob::RetryReply(void)
{
    if (_Escaping)
    {
        PrepareCommand();
    }
    else if (_Plan.GetQueue().Current().ExpectedReply == TReplyType::MODEM_IDENTIFICATION && ++_EntryAttempts <= 4)
    {
        _Escaping = true;
        _CurrentPhase = GUARD;
        _Deadline = millis() + 1100;
    }
    else if (_Plan.GetQueue().Current().ExpectedReply != TReplyType::MODEM_IDENTIFICATION && ++_Attempts < 5)
    {
        PrepareCommand();
    }
    else
    {
        Fail();
    }
}

/** Read up to 128 available bytes and handle a reply or timeout. */
void TWizardRadioJob::TickReading(void)
{
    bool Accepted = false;
    unsigned int Budget = 128;
    while (!Accepted && _SerialExchange.ReadLine(Budget))
    {
        Accepted = AcceptReplyLine();
    }
    if (Accepted && _Escaping)
    {
        PrepareCommand();
    }
    else if (Accepted)
    {
        Advance();
    }
    else if (DeadlinePassed())
    {
        RetryReply();
    }
}

/** Advance the active job without waiting for serial I/O. */
void TWizardRadioJob::Tick(void)
{
    if (_Active)
    {
        switch (_CurrentPhase)
        {
            case QUIET:
            case GUARD:
            case REBOOT:
                TickWaiting();
                break;
            case SEND:
            case CLEANUP:
                TickWriting();
                break;
            case REPLY:
                TickReading();
                break;
        }
    }
}
/** @return Browser request ID for status lookup. */
const String &TWizardRadioJob::GetId(void) const
{
    return _Id;
}

/** @return Terminal result returned by the status endpoint. */
const String &TWizardRadioJob::GetResult(void) const
{
    return _Result;
}

/** @return Current progress label. Never nullptr. */
const char *TWizardRadioJob::GetStage(void) const
{
    return _Stage;
}

/** @return True while the job owns the modem UART. */
bool TWizardRadioJob::IsActive(void) const
{
    return _Active;
}
