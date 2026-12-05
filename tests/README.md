# Tests for Final_Climbing_Code

There are two kinds of test:

| Folder | Runs on | Checks |
|---|---|---|
| `unit/` | your PC | The logic in every module, using fake hardware. Fast; no robot needed. |
| `hardware_tests/` | the Arduino Mega | The real motors, sensors, camera and SD card, with you watching. |

## Unit tests (PC)

These need `g++` and `make`. On Windows, use WSL. From the repo root:

```
wsl make -C tests/unit
```

Each module is built against fake versions of the Arduino core and the libraries in `unit/mocks/`. The fakes simulate the pins, the clock, the distance sensors, the SD card and the camera. The state machine and `setup()` are tested against fake modules in `unit/fakes/`.

| Test file | Module |
|---|---|
| `test_config.cpp` | `config.h`: pins not shared or on the SPI/I2C buses, step timing, limits |
| `test_button.cpp` | `button.cpp`: debounce, one press per push |
| `test_claw.cpp` | `claw.cpp`: drive direction, PWM duty and timing, coasting, switch logic |
| `test_rod.cpp` | `rod.cpp`: DIR and step timing, stops at the limits, jam, slip and sensor faults |
| `test_distance_sensors.cpp` | `distance_sensors.cpp`: XSHUT wake order, addresses, modes, invalid readings |
| `test_camera_logger.cpp` | `camera_logger.cpp`: JPEG saved exactly, file names, `climb.csv` lines, failures |
| `test_climb_state_machine.cpp` | `climb_state_machine.cpp`: every state and fault, plus a simulated climb up and back down |
| `test_main.cpp` | `Final_Climbing_Code.ino`: start-up order, start-up faults, `loop()` |

To add a test, write `TEST(name) { CHECK(...); }` in the matching file and run `make`.

## Hardware tests (Arduino)

1. **Run `hardware_tests/sync_modules.bat`** (or `sync_modules.sh` on Mac/Linux). It copies the current modules from `Final_Climbing_Code/` into `hardware_tests/src/`. Run it again every time you change the robot code. The Arduino IDE can't compile files from another sketch folder, so this copy is needed, and git ignores it.
2. Open `hardware_tests/hardware_tests.ino` and upload it to the Mega.
3. Open the Serial Monitor at **115200 baud** and type a menu key:

| Key | Test |
|---|---|
| `1` | Start button: idle level, a single press, 3 presses counted as 3 |
| `2` | Distance sensors: start-up and addresses, valid and steady readings, compare with a ruler |
| `3` | Claws: open and close each claw, check the right claw moved, grip, driver standby |
| `4` | Rod: a short jog to check direction, then a full extend and retract, timed |
| `5` | Camera + SD: mount the card, take a photo, check `climb.csv` grew |
| `a` | All of the above |
| `l` | Live sensor readings, for setting `RETRACTED_MM`, `EXTENDED_MM` and the heights in `config.h` |

Tests that move hardware ask you to confirm first. Run the rod test with the robot **off the pole**.
