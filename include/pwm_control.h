#ifndef PWM_CONTROL_H_
#define PWM_CONTROL_H_

void initializePWM();
void setHeaterDuty(int dutyPercent);   // 0..100, applied to all heaters, phase-shifted

#endif
