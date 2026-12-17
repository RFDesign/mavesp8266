#include "WizardRadioPlan.h"

#include "ModemReplyParser.h"
#include "rfd900x.h"

#define WIZARD_LOCAL_PREFIX "AT"

/**
 * Convert the wizard mode to the remote modem's SBUS output setting.
 * @param PassThruSelected - Selected passthrough mode.
 * @return SBUS output setting, with zero disabling SBUS.
 */
static int PassThruSettingToSBUSOutSetting(TPPMSBUSPassThruOption PassThruSelected)
{
	switch (PassThruSelected)
	{
		default:
		case DISABLE:
		case PPM:
			return 0;
		case SBUS1:
			return 1;
		case SBUS2_12CH:
			return 2;
		case SBUS2_18CH:
			return 3;
		case SBUS2_1:
			return 4;
		case SBUS1_NOFAIL:
			return 5;
	}
}

/**
 * Queue one modem command or mark the plan incomplete if the queue is full.
 *
 * @param Text - Command including any terminator.
 * @param Label - Progress text. Must not be nullptr.
 * @param ExpectedReply - How to handle the modem response.
 */
void TWizardRadioPlan::AddCommand(String Text, const char *Label, TReplyType ExpectedReply)
{
    if (!_Queue.Add(Text, Label, ExpectedReply))
    {
        _Fits = false;
    }
}

/**
 * Queue a parameter assignment.
 *
 * @param Prefix - AT or RT. Must not be nullptr.
 * @param Parameter - Parameter identifier. Must not be nullptr.
 * @param Value - Value to send.
 * @param Label - Progress text. Must not be nullptr.
 * @param ExpectedReply - How to handle the modem response.
 */
void TWizardRadioPlan::SetParameter(const char *Prefix, const char *Parameter, String Value, const char *Label, TReplyType ExpectedReply)
{
    AddCommand(String(Prefix) + Parameter + "=" + Value + "\r\n", Label, ExpectedReply);
}

/**
 * Queue an assignment for the remote modem, then the local modem.
 *
 * @param Parameter - Parameter identifier. Must not be nullptr.
 * @param Value - Value to send.
 * @param Label - Progress text. Must not be nullptr.
 * @param ExpectedReply - How to handle the modem response.
 */
void TWizardRadioPlan::SetBothParameters(const char *Parameter, String Value, const char *Label, TReplyType ExpectedReply)
{
    SetParameter(WIZARD_REMOTE_PREFIX, Parameter, Value, Label, ExpectedReply);
    SetParameter(WIZARD_LOCAL_PREFIX, Parameter, Value, Label, ExpectedReply);
}

/**
 * Disable the unused pin function before setting the selected mode.
 * @param Prefix - AT or RT. Must not be nullptr.
 * @param Ppm - PPM parameter identifier. Must not be nullptr.
 * @param Sbus - SBUS parameter identifier. Must not be nullptr.
 * @param Mode - Selected passthrough mode.
 * @param SbusValue - Modem-specific SBUS value.
 */
void TWizardRadioPlan::SetPins(const char *Prefix, const char *Ppm, const char *Sbus, TPPMSBUSPassThruOption Mode, int SbusValue)
{
    if (Mode == PPM)
    {
        SetParameter(Prefix, Sbus, WIZARD_SETTING_OFF, "Disabling SBUS");
        SetParameter(Prefix, Ppm, WIZARD_SETTING_ON, "Enabling PPM");
    }
    else
    {
        SetParameter(Prefix, Ppm, WIZARD_SETTING_OFF, "Disabling PPM");
        SetParameter(Prefix, Sbus, String(Mode == DISABLE ? 0 : SbusValue), "Setting SBUS");
    }
}

/**
 * Queue the radio setup commands in staging order.
 *
 * @param Network - Decimal network ID.
 * @param Encryption - Encryption setting, zero or one.
 * @param Key - Encryption key when encryption is enabled.
 * @param Mode - Selected passthrough mode.
 * @param Failsafe - Whether to enable link-loss failsafe.
 */
void TWizardRadioPlan::QueueSettings(const String &Network, const String &Encryption, const String &Key,
                                  TPPMSBUSPassThruOption Mode, bool Failsafe)
{
    AddCommand("\r\nATI\r\n", "Entering command mode", TReplyType::MODEM_IDENTIFICATION);
    AddCommand(WIZARD_BOARD_QUERY "\r\n", "Reading remote board revision", TReplyType::BOARD_REVISION);
    AddCommand("RT&F\r\n", "Staging remote defaults");
    AddCommand("AT&F\r\n", "Staging local defaults");
    SetParameter(WIZARD_LOCAL_PREFIX, PARAM_STATLED_STR, WIZARD_SETTING_ON, "Setting status LED");
    SetBothParameters(PARAM_NETID_STR, Network, "Setting Network ID");
    SetBothParameters(PARAM_ENCRYPT_STR, Encryption, "Setting encryption mode");
    if (Encryption == WIZARD_SETTING_ON)
    {
        SetBothParameters("&E", Key, "Setting encryption key");
    }
    SetBothParameters(PARAM_FRAMELEN_STR, "4000", "Setting frame length", TReplyType::FRAME_LENGTH_ACKNOWLEDGEMENT);
    SetBothParameters(PARAM_AIR_SPEED_STR, "125", "Setting air speed");
    SetPins(WIZARD_REMOTE_PREFIX, PARAM_RCOUT_STR, PARAM_SBUSOUT_STR, Mode, PassThruSettingToSBUSOutSetting(Mode));
    SetParameter(WIZARD_REMOTE_PREFIX, PARAM_SBUS_PPM_FAILSAFE, String(Failsafe ? 1 : 0), "Setting remote failsafe");
    SetPins(WIZARD_LOCAL_PREFIX, PARAM_RCIN_STR, PARAM_SBUSIN_STR, Mode, 1);
}

/** Queue the remote save and reboot before the local save and reboot. */
void TWizardRadioPlan::QueueCommit(void)
{
    AddCommand("RT&W\r\n", "Saving remote radio");
    AddCommand("RTZ\r\n", "Rebooting remote radio", TReplyType::REBOOT);
    AddCommand("AT&W\r\n", "Saving local radio");
    AddCommand("ATZ\r\n", "Rebooting local radio", TReplyType::REBOOT);
}

/**
 * Replace the previous plan with the requested settings and commit commands.
 *
 * @param Network - Decimal network ID.
 * @param Encryption - Encryption setting, zero or one.
 * @param Key - Encryption key when encryption is enabled.
 * @param Mode - Selected passthrough mode.
 * @param Failsafe - Whether to enable link-loss failsafe.
 * @return True if all commands were queued.
 */
bool TWizardRadioPlan::Build(const String &Network, const String &Encryption, const String &Key,
                            TPPMSBUSPassThruOption Mode, bool Failsafe)
{
    _Queue.Clear();
    _Fits = true;
    QueueSettings(Network, Encryption, Key, Mode, Failsafe);
    QueueCommit();
    return _Fits;
}

/**
 * Provide the queue so the wizard can execute and clear the plan.
 *
 * @return Reference to the plan's command queue.
 */
TCommandQueue &TWizardRadioPlan::GetQueue(void)
{
    return _Queue;
}
