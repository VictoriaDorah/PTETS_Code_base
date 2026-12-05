# PTETS


# Run this command after cloning ! 
```
git config core.hooksPath .githooks
```

To disable ( but do not disable ! )
``` 
git config --unset core.hooksPath
```

# Instructions for commits
Assuming you already committed by accident
1. Remove exactly 1 commit softly
`git reset --soft HEAD~1`
2. Stash your changes (saves for later)
`git add .` 
then
`git stash`
3. change to a new branch
`git checkout -b BRANCH_NAME`
4. apply your stash
`git stash apply`
5. commit
`git add .`
`git commit -m'message'`
6. push
`git push`
7 on github, open a PR

# Flashing without a cable (OTA)
The board runs its own Wi-Fi access point, so no lab network or USB cable is needed after the first flash.

**One-time setup**
1. Copy `include/secrets_example.h` to `include/secrets.h` and change the passwords (`secrets.h` is gitignored).
2. In Arduino IDE: Tools > Partition Scheme must have OTA (the default "Default 4MB with spiffs" works; "Huge APP (no OTA)" does not).
3. Flash once over USB.

**Updating from a phone or any device (browser)**
1. Arduino IDE: Sketch > Export Compiled Binary. Grab `PTETS_Code_base.ino.bin` from the `build/` folder (not the `.bootloader.bin` / `.partitions.bin` / `.merged.bin` files).
2. Join Wi-Fi `PTETS-OTA` (or the SSID you set) using `OTA_AP_PASSWORD`.
3. Open http://192.168.4.1, log in with `OTA_USER` / `OTA_PASSWORD`, choose the `.bin`, hit Flash.

**Updating from Arduino IDE over Wi-Fi**
Join the `PTETS-OTA` Wi-Fi, pick the network port `ptets` under Tools > Port, upload as normal, and enter `OTA_PASSWORD` when asked.

Heaters are forced off when an update starts. The relay is currently wired NC, so the heaters are only held off by the MOSFETs while the board reboots - cut heater power before updating if you can.
