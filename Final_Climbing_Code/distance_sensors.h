/*
 * distance_sensors.h - VL53L1X (body length) and VL53L0X (height above ground)
 *
 * TWO SENSORS, ONE I2C ADDRESS
 * Both sensors power up at I2C address 0x29. Each sensor's XSHUT pin is wired
 * to the Mega so they can be woken one at a time: the VL53L1X is woken first
 * and moved to 0x30, then the VL53L0X is woken and stays at 0x29.
 * XSHUT is never driven HIGH from the Mega (5 V logic, the sensor is a 2.8 V
 * part). The pin is held LOW for shutdown and released (INPUT) to wake, and
 * the breakout's own pull-up raises it.
 */

#ifndef DISTANCE_SENSORS_H
#define DISTANCE_SENSORS_H

// Wake the sensors one at a time and give the VL53L1X its own address.
// Call Wire.begin() first. Returns false if either sensor isn't found.
bool initDistanceSensors();

// Distance between body segments in mm, or -1 on a failed reading.
int readBodyMm();

// Height above ground in mm, or -1 on a failed / out-of-range reading.
int readGroundMm();

#endif // DISTANCE_SENSORS_H
