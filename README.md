# 3050-Climbing-Submodule

Code for the inchworm climbing robot: an Arduino Mega 2560 driving two worm-gear claws (TB6612FNG), a stepper that extends the body (TB6600 / DM542-style microstep driver), two time-of-flight distance sensors, and an Arducam that saves a photo to SD on every climbing cycle.

## Repository layout

| Folder | What it is |
|---|---|
| `Final_Climbing_Code/` | The climbing program, split into one module per component |
| `tests/unit/` | Unit tests for every module that run on a PC (no robot needed) |
| `tests/hardware_tests/` | Test sketch that runs on the Mega to check each component |
| `claw_testing/`, `stepper_testing/`, `proximity_testing/`, `cam_sd_testing_main/` | Early stand-alone sketches used to bring up each component |
| `climbing_code_untested/` | Earlier single-file version of the climbing code |

## Final climbing code

Open `Final_Climbing_Code/Final_Climbing_Code.ino` in the Arduino IDE. The other files show up as tabs and are built automatically.

| File | Purpose |
|---|---|
| `Final_Climbing_Code.ino` | `setup()` and `loop()` only |
| `config.h` | **All pins, tuning constants and feature flags.** Change settings here. |
| `claw.h` / `.cpp` | Opening, closing and coasting the claws on the TB6612FNG |
| `rod.h` / `.cpp` | Stepper body extension, with jam and slip detection |
| `distance_sensors.h` / `.cpp` | VL53L1X (body length) and VL53L0X (height above ground) |
| `camera_logger.h` / `.cpp` | Arducam photo to SD, plus a line in `climb.csv` for each photo |
| `button.h` / `.cpp` | Debounced start/pause button |
| `climb_state_machine.h` / `.cpp` | The inchworm cycle, turning around at the top, and fault handling |

**Board:** Arduino Mega 2560. The build uses about 43 KB of flash (16%) and 3 KB of RAM (37%), so it doesn't fit on an Uno.

**Libraries** (install with the Library Manager):
- Adafruit_VL53L0X (Adafruit)
- VL53L1X (Pololu)
- Arducam_Mega
- SD, SPI and Wire (come with the IDE)

**Settings to check in `config.h` before running:**
- `MICROSTEPS` must match the stepper driver's DIP switches.
- `RETRACTED_MM` and `EXTENDED_MM` must match the real body travel. Use the live sensor view in the hardware tests to find them.
- `TOP_HEIGHT_MM` and `BOTTOM_HEIGHT_MM` set where the robot turns around and where it stops.
- Set `USE_CLAW_SWITCHES` to 1 once claw-closed switches are wired to A0/A1.
- Set `USE_START_BUTTON` to 1 once a start/pause button is wired to D4. With 0 (the default) the robot starts on its own.
- `STEP_HIGH_US` and `STEP_LOW_US` set the stepper speed (pulse high and low time, like `stepper_test.ino`).

**How it runs:**
1. At power-on, it closes both claws and reads both sensors.
2. It starts climbing right away (or waits for the start button if `USE_START_BUTTON` is 1).
3. It climbs one inchworm cycle at a time, taking a photo each cycle.
4. At `TOP_HEIGHT_MM` it reverses, and at `BOTTOM_HEIGHT_MM` it stops.

On any fault (sensor failure, a claw slipping, a rod jam) it stops the motors and clamps both claws. Without a button it stays stopped until the board is reset. With the button, pressing it while both claws are holding pauses the climb, and after a fault it recalibrates when the button is pressed.

### Wiring
The code assumes this pinout for the mega

TB6612FNG (Claw motor driver) \
  D22  -> AIN1   Upper claw direction 1 \
  D23  -> AIN2   Upper claw direction 2 \
  D5   -> PWMA   Upper claw speed (PWM) \
  D24  -> BIN1   Lower claw direction 1 \
  D25  -> BIN2   Lower claw direction 2 \
  D6   -> PWMB   Lower claw speed (PWM) \
  D26  -> STBY   Standby (LOW turns all outputs off) \

Stepper driver (TB6600 / DM542) \
  D3   -> PUL+   Step pulse \
  D2   -> DIR+   Direction \

Start button (Optional, USE_START_BUTTON 1, other leg to GND) \
  D4   -> SW     Start / pause, active LOW \

Claw switches (Optional, other leg to GND) \
  A0   -> Upper  Upper claw closed, active LOW \
  A1   -> Lower  Lower claw closed, active LOW \

VL53L1X (Body length · I2C 0x30) \
  D20  -> SDA    I2C data \
  D21  -> SCL    I2C clock \
  D29  -> XSHUT  Shutdown, used to set the address \

VL53L0X (Height above ground · I2C 0x29) \
  D20  -> SDA    I2C data \
  D21  -> SCL    I2C clock \
  D28  -> XSHUT  Shutdown \

Arducam Mega (Camera · SPI) \
  D52  -> SCK    SPI clock \
  D50  -> MISO   SPI data out of module \
  D51  -> MOSI   SPI data into module \
  D7   -> CS     Chip select \

SD card module (Photo + climb.csv log · SPI) \
  D52  -> SCK    SPI clock \
  D50  -> MISO   SPI data out of module \
  D51  -> MOSI   SPI data into module \
  D8   -> CS     Chip select \

All grounds common. D53 = OUTPUT only (SPI master). \

## Tests

See [tests/README.md](tests/README.md) for details.

**Unit tests (PC).** These need `g++` and `make`; on Windows, use WSL. From the repo root:
```
wsl make -C tests/unit
```

**Hardware tests (Mega):**
1. Run `tests/hardware_tests/sync_modules.bat` (or `.sh`). It copies the current modules into the test sketch. Run it again after every code change.
2. Upload `tests/hardware_tests/hardware_tests.ino` to the Mega.
3. Open the Serial Monitor at 115200 baud and pick a test from the menu.

Run the rod test with the robot off the pole.

## Untested climbing code

The earlier full climbing sketch in `climbing_code_untested/` uses the ArduCAM, SD and VL53L0X libraries. These libraries can exceed the Arduino Uno's 32 KB flash limit even after the sketch is optimized, and the Uno has only 2 KB of SRAM. The sketch keeps the image write buffer small and avoids `sprintf` to reduce memory use. If the Arduino IDE reports that the program or dynamic memory is too large, use a larger board such as a Mega 2560, or test the climbing and camera/SD features as separate sketches on the Uno.
