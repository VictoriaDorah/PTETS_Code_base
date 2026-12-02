#ifndef POWER_MAPPING_H_
#define POWER_MAPPING_H_

float mapADCtoTDP(int adcValue);
float calculateHeaterPower(float tdp);
int mapTDPtoDutyPercent(float tdp);

#endif
