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
#include "ui/gfx.h"
#include "ui/helper.h"
#include "ui/main.h"
#include "driver/key.h"


// Swiss REGA E-Kanal: 161.300 MHz, 123.0 Hz CTCSS, ZVEI-1 (70 ms per tone)
#define REGA_FREQ_10HZ       16130000UL
#define REGA_CTCSS_10HZ      1230U
#define ZVEI_TONE_LENGTH_MS  70U

// ZVEI-1 Tone Frequencies: 2-1-4-1-4 (Notruf) and 2-1-3-0-1 (Testruf)
static const uint16_t REGA_TONES_EMERGENCY[5] = { 1160, 1060, 1400, 1060, 1400 };
static const uint16_t REGA_TONES_TEST[5]      = { 1160, 1060, 1270, 2400, 1060 };


static void DrawRegaBanner(uint16_t BgColor, const char *Line1, const char *Line2)
{
    uint16_t SavedFg = gColorForeground;
    uint16_t SavedBg = gColorBackground;
    uint16_t SavedThemeBg = COLOR_BACKGROUND;

    // Draw centered color alert box (X: 10..149, Y: 28..68)
    DISPLAY_Fill(10, 149, 28, 68, BgColor);

    // Override both gColorBackground and COLOR_BACKGROUND so UI_DrawSmallString uses BgColor
    COLOR_BACKGROUND = BgColor;
    gColorBackground = BgColor;
    gColorForeground = COLOR_RGB(31, 63, 31); // Crisp white text

    UI_DrawSmallString(18, 54, Line1, (uint8_t)strlen(Line1));
    UI_DrawSmallString(18, 36, Line2, (uint8_t)strlen(Line2));

    COLOR_BACKGROUND = SavedThemeBg;
    gColorForeground = SavedFg;
    gColorBackground = SavedBg;
}

static bool ConfirmRegaCall(uint16_t bgColor, const char *promptLine)
{
    // Wait until the trigger key (MENU or long-pressed key) is released
    // (SysTick interrupt updates KEY_GetButton() in the background)
    DELAY_WaitMS(50);
    while (KEY_GetButton() != KEY_NONE) {
        DELAY_WaitMS(20);
    }
    DELAY_WaitMS(50);

    DrawRegaBanner(bgColor, promptLine, "PRESS MENU 3S");

    for (uint16_t elapsed = 0; elapsed < 3000; elapsed += 20) {
        KEY_t key = KEY_GetButton();
        if (key == KEY_MENU) {
            while (KEY_GetButton() != KEY_NONE) {
                DELAY_WaitMS(20);
            }
            return true;
        }
        if (key != KEY_NONE) {
            while (KEY_GetButton() != KEY_NONE) {
                DELAY_WaitMS(20);
            }
            UI_DrawMain(true);
            return false;
        }
        DELAY_WaitMS(20);
    }

    // 3-second timeout: cancel safely and restore main screen
    UI_DrawMain(true);
    return false;
}

void REGA_TriggerEmergency(void)
{
    if (!ConfirmRegaCall(COLOR_RED, "CONFIRM NOTRUF? ")) {
        return;
    }
    REGA_TransmitZvei(REGA_TONES_EMERGENCY, "REGA NOTRUF TX  ");
}

void REGA_TriggerTest(void)
{
    if (!ConfirmRegaCall(COLOR_BLUE, "CONFIRM NOTRUF? ")) {
        return;
    }
    REGA_TransmitZvei(REGA_TONES_TEST, "REGA TESTRUF TX ");
}

void REGA_TransmitZvei(const uint16_t tones[], const char message[])
{
    bool bIsEmergency = (tones == REGA_TONES_EMERGENCY);

    // 1. Switch active VFO to Frequency (VFO) mode (protects Memory channels) & unlock TX
    gSettings.WorkMode           = 0;
    gSettings.bFLock             = 0;
    gExtendedSettings.TxProhibit = 0;

    // 2. Tune active VFO to REGA E-Kanal (161.300 MHz, 123.0 Hz CTCSS TX, open RX, Narrow FM, High Power)
    gVfoState[gSettings.CurrentVfo].RX.Frequency    = REGA_FREQ_10HZ;
    gVfoState[gSettings.CurrentVfo].TX.Frequency    = REGA_FREQ_10HZ;
    gVfoState[gSettings.CurrentVfo].RX.CodeType     = CODE_TYPE_OFF;
    gVfoState[gSettings.CurrentVfo].TX.CodeType     = CODE_TYPE_CTCSS;
    gVfoState[gSettings.CurrentVfo].TX.Code         = REGA_CTCSS_10HZ;
    gVfoState[gSettings.CurrentVfo].gModulationType = 0; // FM
    gVfoState[gSettings.CurrentVfo].bMuteEnabled    = 0;
    gVfoState[gSettings.CurrentVfo].bIsNarrow       = 1;
    gVfoState[gSettings.CurrentVfo].bIsLowPower     = 0;
    gVfoState[gSettings.CurrentVfo].Scramble        = 0;

    RADIO_Tune(gSettings.CurrentVfo);

    // 3. Key up transmitter & draw status banner on top
    RADIO_StartTX(false);
    DrawRegaBanner(bIsEmergency ? COLOR_RED : COLOR_BLUE, message, "161.300 MHZ ZVEI");

    // 400 ms carrier + 123.0 Hz CTCSS lead-in
    DELAY_WaitMS(400);

    // 4. Transmit 5-tone ZVEI-1 burst (with speaker sidetone)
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

    DELAY_WaitMS(200);

    // 5. End TX and stay parked on 161.300 MHz RX/TX ready for voice communication
    RADIO_EndTX();
    RADIO_Tune(gSettings.CurrentVfo);
    UI_DrawMain(true);
}

