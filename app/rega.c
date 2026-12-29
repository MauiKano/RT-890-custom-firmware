#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "app/css.h"
#include "app/radio.h"
#include "app/rega.h"
#include "driver/bk4819.h"
#include "driver/delay.h"
#include "driver/speaker.h"
#include "radio/channels.h"
#include "radio/settings.h"
#include "ui/helper.h"

// Swiss REGA E-Kanal: 161.300 MHz, 123.0 Hz CTCSS, ZVEI-1 (70 ms per tone)
#define REGA_FREQ_10HZ       16130000UL
#define REGA_CTCSS_10HZ      1230U
#define ZVEI_TONE_LENGTH_MS  70U

// ZVEI-1 Tone Frequencies: 2-1-4-1-4 (Notruf) and 2-1-3-0-1 (Testruf)
static const uint16_t REGA_TONES_EMERGENCY[5] = { 1160, 1060, 1400, 1060, 1400 };
static const uint16_t REGA_TONES_TEST[5]      = { 1160, 1060, 1270, 2400, 1060 };

void REGA_TriggerEmergency(void)
{
    REGA_TransmitZvei(REGA_TONES_EMERGENCY, "REGA NOTRUF ");
}

void REGA_TriggerTest(void)
{
    REGA_TransmitZvei(REGA_TONES_TEST, "REGA TESTRUF");
}

void REGA_TransmitZvei(const uint16_t tones[], const char message[])
{
    ChannelInfo_t SavedVfo;
    uint8_t SavedFLock = gSettings.bFLock;
    uint8_t SavedTxProhibit = gExtendedSettings.TxProhibit;

    // 1. Save active VFO & temporarily allow TX on 161.300 MHz
    SavedVfo = gVfoState[gSettings.CurrentVfo];
    gSettings.bFLock = 0;
    gExtendedSettings.TxProhibit = 0;

    // 2. Configure active VFO for 161.300 MHz TX/RX, 123.0 Hz CTCSS TX, Narrow FM, High Power
    gVfoState[gSettings.CurrentVfo].RX.Frequency    = REGA_FREQ_10HZ;
    gVfoState[gSettings.CurrentVfo].TX.Frequency    = REGA_FREQ_10HZ;
    gVfoState[gSettings.CurrentVfo].RX.CodeType     = CODE_TYPE_OFF; // Open RX squelch for repeater reply
    gVfoState[gSettings.CurrentVfo].TX.CodeType     = CODE_TYPE_CTCSS;
    gVfoState[gSettings.CurrentVfo].TX.Code         = REGA_CTCSS_10HZ;
    gVfoState[gSettings.CurrentVfo].gModulationType = 0; // FM
    gVfoState[gSettings.CurrentVfo].bMuteEnabled    = 0;
    gVfoState[gSettings.CurrentVfo].bIsNarrow       = 1;
    gVfoState[gSettings.CurrentVfo].bIsLowPower     = 0;
    gVfoState[gSettings.CurrentVfo].Scramble        = 0;

    RADIO_Tune(gSettings.CurrentVfo);
    UI_DrawSmallString(12, 86, message, 12);

    // 3. Key up transmitter (VHF band filter, PA power, 123.0 Hz CTCSS, Red LED)
    RADIO_StartTX(false);

    // 400 ms carrier + 123.0 Hz CTCSS lead-in so REGA repeater squelch opens reliably
    DELAY_WaitMS(400);

    // 4. Transmit 5-tone ZVEI-1 burst into BK4819 TX modulator (with sidetone on speaker)
    SPEAKER_TurnOn(SPEAKER_OWNER_SYSTEM);
    BK4819_EnableTone1(true);
    for (uint8_t i = 0; i < 5; i++) {
        if (tones[i] > 0) {
            BK4819_SetToneFrequency(false, tones[i]);
            DELAY_WaitMS(ZVEI_TONE_LENGTH_MS);
        }
    }
    BK4819_EnableTone1(false);
    BK4819_SetToneFrequency(false, 0);
    SPEAKER_TurnOff(SPEAKER_OWNER_SYSTEM);

    // 200 ms carrier tail with 123.0 Hz CTCSS before unkeying
    DELAY_WaitMS(200);

    // 5. Switch back to RX on 161.300 MHz and listen for 6 seconds for the REGA repeater acknowledgement!
    RADIO_EndTX();
    RADIO_Tune(gSettings.CurrentVfo);
    DELAY_WaitMS(6000);

    // 6. Restore original VFO & TX lock settings
    UI_DrawSmallString(12, 86, "            ", 12);
    gVfoState[gSettings.CurrentVfo] = SavedVfo;
    gSettings.bFLock = SavedFLock;
    gExtendedSettings.TxProhibit = SavedTxProhibit;
    RADIO_Tune(gSettings.CurrentVfo);
}
