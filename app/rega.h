#ifndef APP_REGA_H
#define APP_REGA_H

#include <stdint.h>

void REGA_TriggerEmergency(void);
void REGA_TriggerTest(void);
void REGA_TransmitZvei(const uint16_t tones[], const char message[]);

#endif
