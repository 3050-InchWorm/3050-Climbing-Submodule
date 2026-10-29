# 3050-Climbing-Submodule

## Testing Sketches
There are testing sketches for each component of the robot

## Untested Climbing Code

The full climbing sketch uses the ArduCAM, SD, and VL53L0X libraries. These
libraries can exceed the Arduino Uno's 32 KB flash limit even after the sketch
is optimized, and the Uno also has only 2 KB of SRAM. The sketch keeps the
image write buffer small and avoids `sprintf` to reduce memory use. If the
Arduino IDE reports that the program or dynamic memory is too large, use a
larger board such as a Mega 2560, or test the climbing and camera/SD features
as separate sketches on the Uno.
