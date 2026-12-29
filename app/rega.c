#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "app/css.h"
#include "app/radio.h"
#include "app/rega.h"
#include "driver/beep.h"
#include "driver/bk4819.h"
#include "driver/delay.h"
#include "driver/speaker.h"
#include "radio/channels.h"
#include "radio/settings.h"

// Swiss REGA Emergency Channel: 161.300 MHz, 123.0 Hz CTCSS, ZVEI-1 (70 ms/tone)
#define REGA_FREQ_10HZ       16130000UL
#define REGA_CTCSS_10HZ      1230U
#define ZVEI_TONE_LENGTH_MS  70U

// REGA 5-tone ZVEI-1 selective call sequence (2-1-4-1-4: 1160, 1060, 1400, 1060, 1400 Hz)
static const uint16_t REGA_ZVEI_TONES[5] = { 1160, 1060, 1400, 1060, 1400 };
static char rega_message[16];

void REGA_TriggerCall(void)
{
    REGA_TransmitZvei(REGA_ZVEI_TONES, "REGA 161.300");
}

void REGA_TransmitZvei(const uint16_t tones[], const char message[])
{
    ChannelInfo_t SavedVfo;

    strncpy(rega_message, message, 15);
    rega_message[15] = '\0';

    // 1. Save active VFO state
    SavedVfo = gVfoState[gSettings.CurrentVfo];

    // 2. Configure active VFO for 161.300 MHz TX, 123.0 Hz CTCSS, Narrow FM, High Power
    gVfoState[gSettings.CurrentVfo].RX.Frequency    = REGA_FREQ_10HZ;
    gVfoState[gSettings.CurrentVfo].TX.Frequency    = REGA_FREQ_10HZ;
    gVfoState[gSettings.CurrentVfo].TX.CodeType     = CODE_TYPE_CTCSS;
    gVfoState[gSettings.CurrentVfo].TX.Code         = REGA_CTCSS_10HZ;
    gVfoState[gSettings.CurrentVfo].bMuteEnabled    = 0;
    gVfoState[gSettings.CurrentVfo].bIsNarrow       = 1;
    gVfoState[gSettings.CurrentVfo].bIsLowPower     = 0;
    gVfoState[gSettings.CurrentVfo].Scramble        = 0;

    // 3. Key up transmitter (sets VHF filter, PA power, 123.0 Hz CTCSS, and Red LED)
    RADIO_StartTX(false);

    // 300 ms carrier + 123.0 Hz CTCSS lead-in so REGA mountain repeaters open
    DELAY_WaitMS(300);

    // 4. Transmit 5-tone ZVEI-1 burst (with audible sidetone confirmation)
    BEEP_Enable();
    SPEAKER_TurnOn(SPEAKER_OWNER_SYSTEM);
    for (uint8_t i = 0; i < 5; i++) {
        if (tones[i] > 0) {
            BK4819_SetToneFrequency(false, tones[i]);
            DELAY_WaitMS(ZVEI_TONE_LENGTH_MS);
        }
    }
    BEEP_Disable();

    // 5. Unkey transmitter and restore original VFO state
    RADIO_EndTX();
    gVfoState[gSettings.CurrentVfo] = SavedVfo;
    RADIO_Tune(gSettings.CurrentVfo);
}
