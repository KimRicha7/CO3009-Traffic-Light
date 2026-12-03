# CO3009-Traffic-Light

Two-road traffic light system on the **XNUCLEO-F103RB** board (STM32F103RB), course project for
Microprocessors – Microcontrollers (CO3009), HCMUT.

## Project description

The firmware controls a two-road intersection with two 2-signal traffic light modules, four push buttons,
a DHT20 temperature/humidity sensor and a 16x2 I2C LCD. All work runs on an **O(1) cooperative scheduler**
(10 ms tick from TIM2) and all behaviour is written as **finite state machines** that use only module APIs.

| Mode | Behaviour |
|---|---|
| **AUTOMATIC** (default) | 1 s all-Red, then R1G2 → R1A2 → G1R2 → A1R2. Defaults: Red 5 s, Green 3 s, Amber 2 s. LCD shows the countdown of both roads. |
| **MANUAL** | 1 s all-Red, then Road 2 Green is held. BTN_2 runs a timed Amber, then gives Green to the other road. Presses during clearance/Amber are ignored. |
| **TUNING** | Both roads blink Amber at 1 Hz. Edit Red / Green / Amber; values are saved only if they are in range and **Red = Green + Amber**. |

Safety: the light driver never allows Green on both roads at the same time.
LCD line 2 shows temperature and humidity (DHT20, every 2 s) in AUTOMATIC and MANUAL mode.

### Hardware connections

| Device | Header | STM32 pin |
|---|---|---|
| Traffic light 1 (A, B) | D3, D4 | PB3, PB5 |
| Traffic light 2 (A, B) | D5, D6 | PB4, PB10 |
| BTN_1 … BTN_4 | D7, D8, D9, D10 | PA8, PA9, PC7, PB6 |
| LCD (0x27 / 0x3F) + DHT20 (0x38) | I2C | PB8 (SCL), PB9 (SDA) |
| Heartbeat LED | on-board | PA5 |

Light encoding (A, B): `00` Off, `01` Amber, `10` Green, `11` Red.

## Folder structure

```
CO3009-Traffic-Light/
├── TrafficLight/
│   ├── Core/
│   │   ├── Inc/   global.h, scheduler.h, software_timer.h, button.h, traffic_light.h,
│   │   │          lcd.h, dht20.h, display.h, fsm_mode.h, fsm_automatic.h,
│   │   │          fsm_manual.h, fsm_tuning.h (+ CubeMX headers)
│   │   ├── Src/   main.c, global.c, scheduler.c, software_timer.c, button.c,
│   │   │          traffic_light.c, lcd.c, dht20.c, display.c, fsm_mode.c,
│   │   │          fsm_automatic.c, fsm_manual.c, fsm_tuning.c,
│   │   │          gpio.c, i2c.c, tim.c (CubeMX generated)
│   │   └── Startup/
│   ├── Drivers/   STM32F1xx HAL and CMSIS
│   ├── STM32F103RBTX_FLASH.ld
│   └── TrafficLight.ioc
├── .gitignore
└── README.md
```

## How to build and flash

1. Clone the repository:
   `git clone https://github.com/KimRicha7/CO3009-Traffic-Light.git`
2. Open **STM32CubeIDE** → *File → Open Projects from File System* → select the `TrafficLight` folder.
3. Check the configuration: board NUCLEO-F103RB, *SYS → Debug: Serial Wire*, I2C1 remapped to PB8/PB9.
4. Build with **Ctrl + B**.
5. Connect the board over USB and flash with **Run** (*Run As → STM32 C/C++ Application*).
6. Press the board's **RESET** button once so the program runs outside the debug session.

## How to operate

| Button | AUTOMATIC | MANUAL | TUNING |
|---|---|---|---|
| BTN_1 (D7) | go to MANUAL | go to TUNING | back to AUTOMATIC (unsaved edits discarded) |
| BTN_2 (D8) | – | start Amber, then switch Green to the other road | tap: select Red → Green → Amber; hold 1 s: save |
| BTN_3 (D9) | – | – | +1 s (hold to repeat) |
| BTN_4 (D10) | – | – | −1 s (hold to repeat) |

- After reset the system starts in **AUTOMATIC** mode; LED PA5 blinks every 0.5 s.
- Saving in TUNING: if Red = Green + Amber the LCD shows `SAVED! OK` and the new times are used
  when returning to AUTOMATIC; otherwise it shows `ERR: R != G + A` (or `ERR: RANGE`) and the old times are kept.
  Example of a valid set: R = 8, G = 5, A = 3. Limits: Green 1–60 s, Amber 1–9 s, Red 2–69 s.

Demo video: https://drive.google.com/file/d/1EacqdZR84UedlU_GKphGbVRVh8e7Z_35/view

## Team and branches

| Member | Student ID | Branch | Responsibilities |
|---|---|---|---|
| Pham Nguyen Hoang Ha | 2452296 | tv1 | Scheduler, software timer, mode supervisor, integration |
| Phung Anh Khoa | 2452555 | tv2 | Buttons, traffic lights, AUTOMATIC and MANUAL FSMs |
| Tran Nguyen Nguyen Khoa | 2452563 | tv3 | LCD, DHT20, display, TUNING FSM, report |

- `main`: final submitted version
- `dev`: shared integration branch
- `tv1`, `tv2`, `tv3`: one branch per member, merged into `dev` through Pull Requests
