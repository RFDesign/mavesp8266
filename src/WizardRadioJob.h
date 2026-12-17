#ifndef WIZARD_RADIO_JOB_H
#define WIZARD_RADIO_JOB_H

#include <Arduino.h>
#include "WizardRadioPlan.h"
#include "SerialExchange.h"

/** Cooperative wizard job. Owns the modem UART until completion. */
class TWizardRadioJob
{
public:
    /**
     * Queue the validated settings without accessing the UART.
     * @param RequestID - Browser-generated request ID.
     * @param NetID - Network ID in decimal.
     * @param Encryption - Radio encryption mode, 0 or 1.
     * @param EncryptionKey - Encryption key when enabled.
     * @param Mode - Selected passthrough mode.
     * @param Failsafe - Whether to enable failsafe on link loss.
     */
    void Start(String RequestID, String NetID, String Encryption, String EncryptionKey,
               TPPMSBUSPassThruOption Mode, bool Failsafe);

    /** Process a bounded amount of UART work and return to the main loop. */
    void Tick(void);

    /** @return Browser request ID for status lookup. */
    const String &GetId(void) const;
    /** @return Terminal result returned by the status endpoint. */
    const String &GetResult(void) const;
    /** @return Current progress label. Never nullptr. */
    const char *GetStage(void) const;
    /** @return True while the job owns the modem UART. */
    bool IsActive(void) const;

private:
    /** Browser request ID for status lookup. */
    String _Id;
    /** Terminal result returned by the status endpoint. */
    String _Result;
    /** Current progress label. */
    const char *_Stage = WIZARD_EMPTY_TEXT;
    /** Whether the job owns the modem UART. */
    bool _Active = false;

    enum TPhase
    {
        /** Drain pending input before sending the next command. */
        QUIET,
        /** Wait for the quiet interval before sending the command-mode escape. */
        GUARD,
        /** Transmit the current command. */
        SEND,
        /** Read the expected modem reply. */
        REPLY,
        /** Wait for the modem reboot interval. */
        REBOOT,
        /** Send the command-mode exit sequence after a failure. */
        CLEANUP
    };

    /** Encryption key pending persistence. */
    String _Key;
    /** Whether the remote reboot command was sent. */
    bool _RemoteReboot = false;
    /** Current operation in the serial state machine. */
    TPhase _CurrentPhase;
    /** Retries consumed by the current command. */
    unsigned int _Attempts;
    /** Command-mode escape attempts. */
    unsigned int _EntryAttempts;
    /** Current phase deadline in milliseconds. */
    uint32_t _Deadline;
    /** Remote modem board revision. */
    int _Revision;
    /** Whether the current exchange is a command-mode escape. */
    bool _Escaping;

    /** Command plan and cursor for this save. */
    TWizardRadioPlan _Plan;
    /** Bounded serial I/O for the current exchange. */
    TSerialExchange _SerialExchange;

    bool DeadlinePassed(void) const;
    void PrepareCommand(void);
    void BeginWrite(const String &Text, TPhase Next);
    void Finish(void);
    void Fail(void);
    void Advance(void);
    void CompleteSave(void);
    void TickWaiting(void);
    void CompleteWrite(void);
    void TickWriting(void);
    bool AcceptReplyLine(void);
    void RetryReply(void);
    void TickReading(void);
};

#endif
