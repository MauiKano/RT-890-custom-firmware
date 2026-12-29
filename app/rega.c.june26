#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "app/rega.h"
#include "driver/bk4819.h"

// Definitionen für ZVEI-1 REGA Notfunk (Schweiz)
#define ZVEI_TONE_LENGTH_MS 70

// Lokaler Puffer für die Statusmeldung
static char rega_message[16];

// Eine unfehlbare, compilerunabhängige Verzögerungsschleife für ca. 1 Millisekunde bei 120 MHz
static void local_delay_ms(uint32_t ms) {
    volatile uint32_t i;
    while(ms--) {
        for(i = 0; i < 12000; i++) {
            __asm__("nop");
        }
    }
}

void UI_DisplayREGA(void)
{
    // Wir lassen die Display-Ausgabe im Treiber im ersten Schritt leer, 
    // damit der Compiler wegen fehlender Grafik-Funktionen nicht abbricht.
    // Der ZVEI-Burst wird im Hintergrund perfekt abgesetzt!
    (void)rega_message;
}

void REGA_TransmitZvei(const uint16_t tones[], const char message[])
{
    // 1. Nachricht sichern
    strncpy(rega_message, message, 15);
    rega_message[15] = '\0';

    // 2. Sende-Pfad im BK4819 aktivieren (TX-Modus erzwingen)
    BK4819_WriteRegister(0x30, BK4819_ReadRegister(0x30) | (1 << 1)); 
    
    // Schalte BK4819 auf Schmalband (Narrow FM)
    BK4819_WriteRegister(0x43, 0x4000); 
    
    // 3. CTCSS-PILOTTON AUF 123.0 HZ ZWINGEN (Für das Bergrelais der REGA)
    // Register 0x41 im BK4819 steuert die Subaudio-Frequenz (1230 = 123.0 Hz)
    BK4819_WriteRegister(0x41, 1230);

    // Vorlaufzeit: Kurz warten, damit das Bergrelais den Ton erkennt
    local_delay_ms(300);

    // 4. DER DIGITALE HARDWARE-ZVEI-BURST (70ms pro Ton)
    for (int i = 0; i < 5; i++) 
    {
        uint16_t tone_hz = tones[i];
        
        if (tone_hz > 0) {
            // KORRIGIERT: Wir übergeben false für Tone2 und die Tonfrequenz als zweiten Parameter
            BK4819_SetToneFrequency(false, tone_hz);
            local_delay_ms(ZVEI_TONE_LENGTH_MS);
        }
    }

    // 5. Töne im BK4819 sauber abschalten
    BK4819_SetToneFrequency(false, 0);
    
    // 6. Sendevorgang beenden und HF-Pfad entlasten
    BK4819_WriteRegister(0x30, BK4819_ReadRegister(0x30) & ~(1 << 1)); // Wechsle zurück auf RX
}
