# PTETS

**Team Incendicool** · CEG4912/4913 Capstone

Niyol Jha · Victoria Dorah · Pierre Georges · Sherman Leung · Matthew Olivera

## What this is
An ASIC thermal emulator. Instead of burning through real ASICs to characterize a cooling solution, companies can drop this in as a stand-in: 8 cartridge heaters reproduce the heat output (TDP) of the customer's ASIC form factor, so the thermal setup can be tested without risking real silicon.

An ESP32 controls the heaters. Turning the potentiometer sets the target TDP (0 to 320 W, in 25% steps). The firmware drives the heaters with phase-shifted PWM so the power rail sees a steady load, and reports the ambient temperature over serial.

| Pot input | ADC | TDP | Per heater | PWM duty |
|---|---|---|---|---|
| 0 V | 0 | 0 W | 0 W | 0% |
| 0.825 V | 1024 | 80 W | 10 W | 25% |
| 1.65 V | 2048 | 160 W | 20 W | 50% |
| 2.475 V | 3071 | 240 W | 30 W | 75% |
| 3.3 V | 4095 | 320 W | 40 W | 100% |

## Repo layout
```
PTETS_Code_base.ino     setup()/loop(): read pot -> map -> set heaters -> telemetry
include/
  config.h              tunables: TDP range, PWM freq/resolution, relay polarity, ADC/temp settings
  esp32_rtu_pins.h      board pin map
  secrets_example.h     template for Wi-Fi/OTA passwords (copy to secrets.h)
  *.h                   module headers
src/
  adc_input.cpp         potentiometer read (averaged)
  power_mapping.cpp     ADC -> TDP -> per-heater power -> duty
  pwm_control.cpp       4-phase heater PWM + load relay
  temp_sensor.cpp       MCP9808 ambient temp sensor (I2C)
  ota_update.cpp        wireless flashing (Wi-Fi AP + web upload / Arduino OTA)
```

## Flashing the firmware

### 1. One-time setup
1. Install [Arduino IDE 2](https://www.arduino.cc/en/software).
2. Add ESP32 support: **Tools > Board > Boards Manager**, search `esp32`, install **esp32 by Espressif Systems**.
3. Clone the repo:
   ```
   git clone https://github.com/VictoriaDorah/PTETS_Code_base.git
   ```
   The folder name must stay `PTETS_Code_base` to match the `.ino` (rename it if you downloaded a ZIP and got `PTETS_Code_base-main`).
4. Set the passwords: copy `include/secrets_example.h` to `include/secrets.h` and change all the values. `secrets.h` is gitignored, so it never gets pushed. If you skip this step the build warns and uses the default passwords from the repo, which means anyone who has seen the repo can flash the board.
5. Open `PTETS_Code_base.ino` in Arduino IDE and set:
   - **Tools > Board:** ESP32 Dev Module
   - **Tools > Partition Scheme:** Default 4MB with spiffs (anything with OTA works; *not* "Huge APP (no OTA)")

### 2. First flash (USB, required once)
1. **Turn off the heater supply.**
2. Plug the ESP32 into your computer over USB.
3. **Tools > Port:** pick the board's serial port.
4. Click **Upload**.
   - If it hangs on `Connecting...`, hold the board's **BOOT** button until the upload starts.
   - If it still won't flash, disconnect whatever is on GPIO2 (PWM4 gate). It's a boot strapping pin.
5. Open **Tools > Serial Monitor** at **115200 baud**. You should see `PTETS: TDP control up`, the OTA access point name, and a status line every 0.5 s.

### 3. Later updates (wireless, no cable)
The board runs its own Wi-Fi network, so you don't need the lab Wi-Fi or a laptop plugged in.

**Option A: from a phone or any browser**
1. In Arduino IDE: **Sketch > Export Compiled Binary**.
2. Take `PTETS_Code_base.ino.bin` from the `build/` folder (not the `.bootloader`, `.partitions` or `.merged` files) and get it onto your phone/device.
3. Join the Wi-Fi network `OTA_AP_SSID` (default `PTETS-OTA`) using `OTA_AP_PASSWORD`.
4. Open **http://192.168.4.1**, log in with `OTA_USER` / `OTA_PASSWORD`.
5. Choose the `.bin` and hit **Flash**. The board reboots into the new firmware when it's done.

**Option B: from Arduino IDE over Wi-Fi**
1. Join the `PTETS-OTA` Wi-Fi from your laptop.
2. **Tools > Port:** pick the network port `ptets`.
3. Click **Upload** and enter `OTA_PASSWORD` when asked.

## Safety notes
- The load relay on the current PCB is wired **NC**. `RELAY_ACTIVE_LOW` in `config.h` is set to `1` to match. Set it to `0` once the relay is reworked to NO.
- Because of the NC relay, the heaters are only held off by the MOSFETs whenever the ESP32 is unpowered, booting, flashing or crashed. **Cut heater power before flashing or resetting**, and don't leave the rig running unattended.
- The firmware turns the heaters off when an OTA update starts, but the reboot afterwards still falls under the point above.
- There is no thermal runaway cutoff yet. Fit a thermal fuse in series with the heater supply before running at high TDP.

## Git workflow

### Run this command after cloning!
```
git config core.hooksPath .githooks
```

To disable (but do not disable!)
```
git config --unset core.hooksPath
```

### If you committed to main by accident
1. Remove exactly 1 commit softly
`git reset --soft HEAD~1`
2. Stash your changes (saves for later)
`git add .`
then
`git stash`
3. Change to a new branch
`git checkout -b BRANCH_NAME`
4. Apply your stash
`git stash apply`
5. Commit
`git add .`
`git commit -m'message'`
6. Push
`git push`
7. On GitHub, open a PR
