#ifndef SECRETS_H_
#define SECRETS_H_

// Copy this file to include/secrets.h (gitignored) and change the values.
// If secrets.h is missing the build falls back to these defaults and
// prints a warning - anyone who has read the repo can then flash your board.

#define OTA_AP_SSID     "PTETS-OTA"
#define OTA_AP_PASSWORD "change-me-123"   // Wi-Fi password, min 8 chars
#define OTA_USER        "admin"           // web upload page login
#define OTA_PASSWORD    "change-me-123"   // web page + Arduino IDE OTA password

#endif
