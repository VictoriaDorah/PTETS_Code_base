#ifndef OTA_UPDATE_H_
#define OTA_UPDATE_H_

// Wireless firmware updates. The ESP32 runs its own Wi-Fi access point, so
// no lab network or laptop cable is needed:
//   - Browser: join the PTETS Wi-Fi from a phone/laptop, open
//     http://192.168.4.1, log in, upload the .bin
//   - Arduino IDE: pick the network port "ptets" under Tools > Port
// Heaters are forced off as soon as an update starts.
void initializeOTA();
void handleOTA();   // call every loop()

#endif
