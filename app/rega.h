#ifndef APP_REGA_H
#define APP_REGA_H

#include <stdint.h>

void UI_DisplayREGA(void);
void REGA_TransmitZvei(const uint16_t tones[], const char message[]);

#endif
#ifndef VFO_CONFIGURE_RELOAD
#define VFO_CONFIGURE_RELOAD 1
#endif
