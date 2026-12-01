// TOF400C (VL53L1X) distance in inches and feet
// Wiring: VIN -> 5V, GND -> GND, SDA -> A4, SCL -> A5
// Open the Serial Monitor at 9600 baud. Type 's' + Enter to stop.

#include <Wire.h>
#include <VL53L1X.h>

VL53L1X sensor;

const float MM_PER_INCH = 25.4;
const float INCHES_PER_FOOT = 12.0;

void setup() {
  Serial.begin(9600);
  Wire.begin();

  sensor.setTimeout(500);
  if (!sensor.init()) {
    Serial.println("Sensor not found - check wiring");
    while (1);
  }

  sensor.setDistanceMode(VL53L1X::Long);     // up to ~4 m (~13 ft)
  sensor.setMeasurementTimingBudget(50000);  // 50 ms per reading
  sensor.startContinuous(50);

  Serial.println("Distance readings:");
}

void loop() {
  // Type 's' in the Serial Monitor to stop the program
  if (Serial.available() && Serial.read() == 's') {
    sensor.stopContinuous();
    Serial.println("Stopped");
    while (1);
  }

  int distance_mm = sensor.read();

  if (sensor.timeoutOccurred()) {
    Serial.println("timeout - check wiring");
    return;
  }

  // Skip readings the sensor flags as unreliable
  if (sensor.ranging_data.range_status != VL53L1X::RangeValid) {
    Serial.println("out of range / no valid target");
    return;
  }

  // Convert millimeters to inches and decimal feet
  float distance_in = distance_mm / MM_PER_INCH;
  float distance_ft = distance_in / INCHES_PER_FOOT;

  // Split into whole feet + leftover inches (e.g. 3 ft 4.5 in).
  // Round to the nearest 0.1 in first so it never prints "0 ft 12.0 in".
  float rounded_in = round(distance_in * 10) / 10.0;
  int whole_feet = (int)(rounded_in / INCHES_PER_FOOT);
  float leftover_in = rounded_in - whole_feet * INCHES_PER_FOOT;

  Serial.print(distance_in, 2);
  Serial.print(" in  |  ");
  Serial.print(distance_ft, 2);
  Serial.print(" ft  |  ");
  Serial.print(whole_feet);
  Serial.print(" ft ");
  Serial.print(leftover_in, 1);
  Serial.println(" in");
}
