#ifndef WIZARD_RADIO_PLAN_H
#define WIZARD_RADIO_PLAN_H

#include "CommandQueue.h"

#define WIZARD_SETTING_OFF "0"
#define WIZARD_SETTING_ON "1"
#define WIZARD_EMPTY_TEXT ""
#define WIZARD_REMOTE_PREFIX "RT"

typedef enum
{
	/** Disable PPM and SBUS passthrough. */
	DISABLE = 0,
	/** Enable PPM passthrough. */
	PPM = 1,
	/** Enable SBUS1 passthrough. */
	SBUS1 = 2,
	/** Enable 12-channel SBUS2 passthrough. */
	SBUS2_12CH = 3,
	/** Enable 18-channel SBUS2 passthrough. */
	SBUS2_18CH = 4,
	/** Enable SBUS2/1 passthrough. */
	SBUS2_1 = 5,
	/** Enable SBUS1 passthrough without failsafe. */
	SBUS1_NOFAIL = 6,
} TPPMSBUSPassThruOption;

/** Builds and owns the ordered commands for a wizard save. */
class TWizardRadioPlan
{
public:
    bool Build(const String &Network, const String &Encryption, const String &Key,
               TPPMSBUSPassThruOption Mode, bool Failsafe);
    TCommandQueue &GetQueue(void);

private:
    /** Commands staged for execution by the wizard job. */
    TCommandQueue _Queue;
    /** Whether all commands fit in the queue. */
    bool _Fits = true;

    void AddCommand(String Text, const char *Label, TReplyType ExpectedReply = TReplyType::ACKNOWLEDGEMENT);
    void SetParameter(const char *Prefix, const char *Parameter, String Value, const char *Label,
                      TReplyType ExpectedReply = TReplyType::ACKNOWLEDGEMENT);
    void SetBothParameters(const char *Parameter, String Value, const char *Label,
                           TReplyType ExpectedReply = TReplyType::ACKNOWLEDGEMENT);
    void SetPins(const char *Prefix, const char *Ppm, const char *Sbus,
                 TPPMSBUSPassThruOption Mode, int SbusValue);
    void QueueSettings(const String &Network, const String &Encryption, const String &Key,
                       TPPMSBUSPassThruOption Mode, bool Failsafe);
    void QueueCommit(void);
};

#endif
