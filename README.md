# CAN bus dashboard and PID logger for Mazda MX-5 NC, on Raspberry Pi 3B

A touchscreen instrument cluster, race dashboard and data logger for the Mazda MX-5 NC.
It is **fully functional**, and I have been using it **daily** in my MX-5 for a year and a half. It is **stable** (enough for me, at least).

![Main dashboard](screenshots/dash_main_driving.png)

## Hardware

- Raspberry Pi 3B+ ~43€
- HDMI 8" mini display 1280x800 with touch panel (https://www.amazon.fr/dp/B0D44FSM6Z) ~80€
- GPS USB VK-162 https://www.amazon.fr/dp/B078Y52FGQ ~23€
- USB CAN bus adapter InnoMaker https://www.amazon.fr/dp/B09K3LL93Q https://github.com/INNO-MAKER/usb2can ~46€
- 8-22V to 5V 3A DC/DC converter
- Optional wideband lambda controller LSU4.9 https://www.14point7.com/products/spartan-3-v2
- Optional IMU module (accelerometer and gyroscope): WT901C-TTL, 3-axis accelerometer, gyroscope, magnetometer, inclinometer, MPU9250 https://www.amazon.fr/dp/B08SQ7ZV5M
- Optional RTC module (DS3231) for a faster GPS fix, such as https://www.amazon.fr/dp/B07RDHPYJD ~3€
- Optional, for oil temperature and pressure:
  - Arduino Uno R3 ~23€
  - [DFR0105 Power Shield](https://wiki.dfrobot.com/Power_Shield__SKU_DFR0105_) ~16€
  - Bosch 0 261 230 340 sensor (or equivalent) ~100€
  - 1/4" NPT male to M10x1 female metric adapter

<p>
  <img src="incar/raspberry_pi_behind_screen.jpg" width="49%" alt="Raspberry Pi 3B+ mounted behind the screen">
  <img src="incar/screen_on_bench.jpg" width="49%" alt="Screen on the bench, showing simulated values">
</p>

The Raspberry Pi is mounted behind the screen (left). On the bench, without CAN bus, the dashboard shows simulated values (right).

### Wiring

```mermaid
block-beta
    columns 7

    space space KEY["USB storage<br/>(records)"] space:4
    space:7
    SCREEN["8 inch HDMI<br/>touchscreen"] space PI["Raspberry Pi 3B+"] space:4
    space:7
    space:2 HUB["USB hub"] space ARDUINO["Arduino Uno"] space OIL["Bosch oil temp.<br/>and pressure sensor"]
    space:7
    GPS["GPS<br/>VK-162"] IMU["IMU<br/>WT901C"] CANUSB["InnoMaker<br/>USB CAN adapter"] space:4
    space:7
    space:2 CANY(("CAN bus<br/>Y junction")) space:4
    space:7
    OBD["OBD2 port<br/>(ECU)"] space:3 SPARTAN["14point7<br/>Spartan 3 V2"] space:2

    PI -- "USB" --- KEY
    PI -- "HDMI + 2x USB" --- SCREEN
    PI -- "USB" --- HUB

    HUB -- "USB" --- GPS
    HUB -- "USB" --- IMU
    HUB -- "USB" --- CANUSB
    HUB -- "USB" --- ARDUINO

    ARDUINO --- OIL
    ARDUINO -- "serial link" --- SPARTAN

    CANUSB -- "CAN" --- CANY
    CANY -- "CAN" --- OBD
    CANY -- "CAN" --- SPARTAN
```

The screen uses one HDMI cable and two USB ports (touch and power).

## Overview

The project has two main parts:

| Part | Folder | Content |
| --- | --- | --- |
| **Dashboard application** | [c_lvgl/lv_port_linux](c_lvgl/lv_port_linux) | C application built with [LVGL](https://lvgl.io/) 9.3: dashboards, CAN bus acquisition, GPS, IMU, logging |
| **Operating system** | [rpi](rpi) | Custom Raspberry Pi image (Raspberry Pi OS Bookworm, 64-bit) generated with [ISAR](https://github.com/ilbers/isar) |

[python_pygame](python_pygame) is the early prototype written with [pygame](https://www.pygame.org). It is no longer used and is only kept for history.

### Highlights

- **Boots and displays gauges in less than 20 seconds**, typical 18 sec.
- **The dashboard appears on screen automatically, as soon as the boot is done**: no login, no command to type
- **Touchscreen menus**: change dashboard, record PIDs, take a screenshot, run actions
- Direct CAN bus access at 500 kbit/s (Linux SocketCAN): OBD-II (Mode 01), Mazda Mode 22 and RAM reads with Mode 23
- CSV logs compatible with [MegaLogViewer HD](https://www.efianalytics.com/MegaLogViewerHD/)
- GPS (speed, position, time), IMU (accelerations, attitude) and wideband lambda support

## In the car

The screen is installed in front of the stock instrument cluster. The small box on top of the dashboard is the Arduino display (oil temperature and pressure, wideband lambda).

<p>
  <img src="incar/stock_cluster.jpg" width="49%" alt="Stock instrument cluster">
  <img src="incar/installed_front.jpg" width="49%" alt="Screen installed in front of the instrument cluster">
</p>
<p>
  <img src="incar/cockpit.jpg" width="99%" alt="Cockpit overview">
</p>

## Project history and use of AI

The project started in **January 2025**, after log analysis using a Tactrix OpenPort 2.0 and [FORScan](https://forscan.org/). As a geek, I wanted to have better understanding on how the ECU works.
Analysis with [Ghidra](https://ghidra-sre.org/) (engine computer firmware) and [SavvyCAN](https://www.savvycan.com/) (CAN bus frames) quickly followed 😅

I also wanted to view the data more or less in real time, and to record it at a high number of PIDs per second for post-analysis.

The project was initially **100% human-made**, then AI was used later to:

- optimize PID acquisition: slightly more PIDs per second, and better reliability;
- add some screens, such as IMU, DTC scan, graphs, circuit and tripmaster.
- do some doc : https://mx5nc-dev.github.io/mx5nc-ecuanalysis/en/index.html

The primary screens, **main**, **race** and **status**, were originaly made by hand, but then the AI help to improve and optimize my LVGL objects.

## Dashboards

The application starts on the main dashboard. The left and right arrows of the top bar cycle through the screens:

**Main** → Tripmaster → Circuit → Inputs → DTC → Race → Status → Graphs → IMU → Main

The top bar is common to all screens: GPS date and time, `REC PIDS` button, `SAVE SCREEN` button (PNG saved in `/data`), previous and next arrows, CPU frequency and temperature, CAN requests sent (TX) and answers received (RX) per second.

### Main

RPM gauge with gear indicator, ECU and GPS speed, check engine and fan lamps, closed loop / idle / knock mode indicators, engine values (temperatures, oil pressure, load, injection, ignition, knock...), fuel trim dial, stock and wideband lambda, speed bar.

![Main dashboard](screenshots/dash_main.png)

### Race

Large RPM gauge with gear and speed, surrounded by bar gauges: temperatures, oil, load, MAF, fuel trim, lambda, throttle, injector duty, spark advance, variable timing, MAP and catalyst temperature.

![Race dashboard](screenshots/dash_race.png)

### Status

Health of the system: application version, CPU, RAM, rendering, CAN bus, GPS, wideband controller, IMU and last serial messages.

![Status screen](screenshots/dash_status.png)

### Graphs

Live strip charts: RPM / load / lambda, spark advance / knock retard / variable timing, and knock sensor signals.

![Graphs dashboard](screenshots/dash_graphs.png)

### IMU

Lateral, longitudinal and vertical acceleration over the last 15 seconds, artificial horizon (roll and pitch), yaw, yaw rate and IMU calibration button.

![IMU dashboard](screenshots/dash_imu.png)

### DTC

Scan and clear the Diagnostic Trouble Codes of the engine computer.

![DTC screen](screenshots/dash_dtc.png)

### Tripmaster

Two independent trips (A and B): distance, moving time, total time, average speeds and maximum speed. A long press resets a trip.

![Tripmaster](screenshots/dash_tripmaster.png)

### Circuit

GPS timer for circuits and routes. A first run records the track; the next ones are timed against it, with the gap to the best time and the position on the track map.

| Recording a new route | Timing a saved route |
| --- | --- |
| ![Recording a new route](screenshots/dash_circuit_new_route.png) | ![Timing a saved route](screenshots/dash_circuit_timing_ahead.png) |

### Inputs

State of the switches read from the engine computer (brake, clutch, neutral, fans, intake valves...) and of the cruise control stalk.

![Inputs screen](screenshots/dash_inputs.png)

## Data logging

Press `REC PIDS` to start or stop a recording. The file `record_YYYYMMDD-HHMMSS.csv` is written to the USB key when one is plugged in, otherwise to `/data` on the SD card.

About 200 to 240 answers per second are received from the car (RX counter of the top bar). A CSV row is written about 100 times per second, each column holding the last value received.

### MegaLogViewer HD

Time series:

![MegaLogViewer HD log viewer](screenshots/mlv_log_viewer_track.png)

Scatter plots, including the track drawn from the GPS position:

![MegaLogViewer HD scatter plots](screenshots/mlv_scatter_plots_track.png)

Track colored by lateral acceleration:

![Track colored by lateral acceleration](screenshots/mlv_track_lateral_acceleration.png)

Fuel trim table (load vs. RPM):

![MegaLogViewer HD table generator](screenshots/mlv_table_fuel_trim.png)

More views from another log:

![MegaLogViewer HD torque and stability control channels](screenshots/mlv_log_viewer_torque_dsc.png)

![MegaLogViewer HD additional scatter plots](screenshots/mlv_scatter_plots_road.png)

### Recorded channels

Example log: `record_20261111-111810.csv` (about 61 MB, 22 minutes, 126,990 rows).
Its header has 77 columns: `sample` (row number), `time` (seconds since the start of the recording) and the 75 channels below.

#### OBD-II PIDs (Mode 01)

| Column | PID | Unit | Description |
| --- | --- | --- | --- |
| FUELSYS | 0x03 | | Fuel system status: 0 off, 1 open loop (cold), 2 closed loop, 4 open loop, 8 open loop (fault), 16 closed loop (fault) |
| LOAD_CALC | 0x04 | % | Calculated engine load |
| ECT | 0x05 | °C | Engine coolant temperature |
| STFT | 0x06 | % | Short term fuel trim |
| LTFT | 0x07 | % | Long term fuel trim |
| MAP | 0x0B | kPa | Intake manifold pressure |
| RPM | 0x0C | rpm | Engine speed |
| VSS | 0x0D | km/h | Vehicle speed |
| SPARKADV | 0x0E | ° | Spark advance |
| IAT | 0x0F | °C | Intake air temperature |
| MAF | 0x10 | g/s | Mass air flow |
| TP | 0x11 | % | Throttle position |
| Lambda | 0x34 | λ | Measured lambda (stock sensor) |
| CAT11_DSD | 0x3C | °C | Catalyst temperature |
| VPWR | 0x42 | V | Control module voltage |
| LOAD_ABS | 0x43 | % | Absolute load |
| EQ_RAT_DSD | 0x44 | λ | Commanded lambda |

#### Mazda PIDs (Mode 22)

| Column | DID | Unit | Description |
| --- | --- | --- | --- |
| FUEL_PW | 0x1410 | ms | Injector pulse width |
| KNOCKR | 0x1746 | ° | Knock retard |
| MAFV | 0x1177 | V | MAF sensor voltage |
| IDLE | 0x096E | rpm | Idle speed target |
| SCCS_V | 0xA216 | V | Cruise control stalk voltage |
| ETC_DSD | 0x091A | ° | Desired throttle angle |
| ETC_ACT | 0x093C | ° | Actual throttle angle |
| APP | 0x1340 | % | Accelerator pedal position |
| VT_ACT | 0x16CD | ° | Actual variable valve timing advance |

#### Switches (Mode 22 bit fields)

`SW1` to `SW6` are the raw words; the other columns are the flags extracted from them.

| Raw column | DID | Flag columns |
| --- | --- | --- |
| SW1 | 0x1101 | `ACCS_SW` (A/C request), `BOO_SW` (brake applied), `INGEAR_SW` (in gear), `PSP_SW` (power steering pressure) |
| SW2 | 0x1103 | `FAN1`, `FAN2` (radiator fans), `IMRC` (intake runner control) |
| SW3 | 0x0967 | `FAN3` (radiator fan) |
| SW4 | 0x1706 | `HIDET` (high detonation mode), `LAMBDA_SW` (alternative lambda source) |
| SW5 | 0x160D | `IMTV` (variable intake valve) |
| SW6 | 0xA211 | `CPP_SW` (clutch pedal), `BPA_SW` (brake pressure), `NOT_IDLE` (idle validation switch, to be confirmed) |

#### RAM variables (Mode 23)

| Column | Description |
| --- | --- |
| LOAD_U | Uncorrected engine load |
| LOAD_S | Scaled engine load (no longer recorded) |

#### Other variables

| Source | Column | Unit | Description |
| --- | --- | --- | --- |
| Computed | FT | % | Total fuel trim (STFT + LTFT) |
| Computed | GEAR | | Gear, from the speed / RPM ratio |
| Computed | DUTY | % | Injector duty cycle |
| Computed | FAN | | Fan speed: 0 off, 1 low, 2 medium, 3 full |
| Computed | CC | | Cruise control button: 0 on/off, 1 cancel, 2 set, 3 resume, 4 none |
| Arduino (USB serial) | OILT | °C | Oil temperature |
| Arduino (USB serial) | OILP | kPa | Oil pressure |
| Arduino (USB serial) | LSU49_A | λ | Wideband lambda |
| Arduino (USB serial) | SP_HEATER_A | | Wideband heater state |
| Spartan 3 (CAN) | LSU49 | λ | Wideband lambda |
| Spartan 3 (CAN) | SP_TEMP | °C | Wideband sensor temperature |
| Spartan 3 (CAN) | SP_STAT | | Wideband controller status |
| GPS | VGPS | km/h | Speed reported by the receiver |
| GPS | VGPS2 | km/h | Speed computed from successive positions |
| GPS | LAT, LONG | ° | Position |
| GPS | ALT | m | Altitude |
| IMU | ROLL, PITCH, YAW | ° | Attitude |
| IMU | ACC_X, ACC_Y, ACC_Z | g | Accelerations |
| IMU | GYRO_X, GYRO_Y, GYRO_Z | °/s | Angular rates |
| Mode 22 (0x174E) | TESTCC | λ | Test channel, identified as a lambda value (no longer recorded) |

#### Channels added since this log

The current version also records:

| Columns | Description |
| --- | --- |
| `KS_MAG`, `KS_BG`, `KS_THR`, `KS_EMA` | Knock sensor magnitude, background, threshold and average (Mode 23) |
| `KNOCKR_ACC` | Knock retard accumulator (Mode 23) |
| `VCT_ACT`, `VCT_DES`, `VT_ACT_ERR` | Actual and desired variable valve timing (Mode 23), and its error (Mode 22) |
| `TQ_DRIVER`, `TQ_FINAL`, `TQ_EST`, `TQ_IND`, `BMEP` | Torque values and mean effective pressure (Mode 23) |
| `DSC_LIMIT`, `DSC_REQ`, `SW7`, `DSC_TQ` | Stability control torque limit and request (Mode 23), and torque reduction flag (Mode 22) |
| `VSS_RL`, `VSS_RR` | Rear wheel speeds, raw values (Mode 23) |
| `IPW_TIPIN`, `DFCO_MULT` | Tip-in enrichment and deceleration fuel cut multiplier (Mode 23) |
| `MIL_SW`, `PNP_SW` | Check engine lamp and neutral switch (Mode 22) |
| `DTC_CNT`, `DTC_CNTD` | Stored and active trouble code counts (Mode 22) |
| `ODO` | Distance travelled since start-up, from CAN frames (km) |

> Mode 23 RAM addresses are specific to one engine computer software (LFH9EE). Check them before using this on another car.

See also the [polling speed study](c_lvgl/lv_port_linux/src/POLLING_VITESSE_INTERROGATION_LFH9EE.md) (in French).

## How to build

### Raspberry Pi image

The image is built with [ISAR](https://github.com/ilbers/isar). It:

- is based on Raspberry Pi OS Bookworm, 64-bit;
- configures the 1280x800 HDMI display and the DS3231 RTC;
- logs in automatically on the console and starts the dashboard;
- disables services that are useless in a car;
- includes `gpsd`, `can-utils`, SSH and the tools needed to build the application;
- has a separate `/data` partition for the application and the logs.

To build it, you need Docker and `yq`. From the root of the repository:

```bash
git clone https://github.com/ilbers/isar
cd rpi
./build.sh
```

The image is generated in `output/build/tmp/deploy/images/rpi-arm64-v8/`. Write the `.wic` file to an SD card.

At boot, the application is started from `/data/lv_port_linux/build/bin/main`: it has to be built or copied there.

### Dashboard application

Developed with Debian 12 Bookworm, GCC 12.2 and LVGL 9.3 (included in the repository).

Simulator on a PC (SDL2 window, simulated values when there is no CAN bus):

```bash
cd c_lvgl/lv_port_linux
sudo apt install build-essential libsdl2-dev libgps-dev
make -j$(nproc) USE_SDL=1
./build/bin/main
```

Cross-build for the Raspberry Pi with Docker (result in `build-aarch64/bin/main`):

```bash
make docker-aarch64
```

Native build on the Pi (Linux framebuffer and evdev):

```bash
sudo apt install build-essential libgps-dev
make -j$(nproc) USE_SDL=0
./build/bin/main
```

The user running the dashboard needs access to `/dev/fb0` and `/dev/input/*` (`video` and `input` groups).

Run with `--debug` to print the values acquired from the CAN bus, the serial port and the GPS.

## Python prototype (history)

[python_pygame](python_pygame) was the prototype of the project, developed on Debian 10 Buster (RetroPie) with Python 3.7, pygame 1.9.4, python3-can, python3-gps, python3-wrapt and python3-numpy.

## TODO

- Read more raw CAN bus frames (RPM, speed, brake pressure, 4 wheel speeds, steering wheel angle...), analysis with [SavvyCAN](https://www.savvycan.com/)
- Fuel level indicator
- Fuel consumption counters
- More dashboards

## License

This project is released under the [GNU General Public License version 2](LICENSE).

Third-party components keep their own licenses: [LVGL](c_lvgl/lv_port_linux/lvgl/LICENCE.txt), the [LVGL Linux port](c_lvgl/lv_port_linux/LICENSE) and [kas-container](rpi/kas-container) are under the MIT license.
