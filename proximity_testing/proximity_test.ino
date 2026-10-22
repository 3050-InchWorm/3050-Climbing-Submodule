#include <Adafruit_VL53L0X.h>

//Body distances based on proximity sensor readings. 
const int RETRACTED_MM = 40;
const int EXTENDED_MM  = 140;
const unsigned int STEP_DELAY_US = 800;     // step pulse half-period

//Proximity Sensor
const int prox_slc = A5; // Slave select pin
const int prox_sda = A4; // SDA pin
Adafruit_VL53L0X lox;
void setup() {
    Serial.begin(115200);
    while (!Serial) delay(10); // wait for serial port to connect. Needed for native USB

    // Initialize I2C for proximity sensor
    Wire.begin();
    lox.begin();   // default I2C address 0x29
    if (!proxBegin()) {
        Serial.println(F("Proximity sensor not found"));
        while (1) delay(10);
    }
}

void loop() {
    int mm = readProxMm();
    if (mm < 0) {
        Serial.println(F("Sensor error"));
    } else {
        Serial.print(F("Distance: "));
        Serial.print(mm);
        Serial.println(F(" mm"));
    }
    delay(1000);
}

int readProxMm() {
    VL53L0X_RangingMeasurementData_t m;
    lox.rangingTest(&m, false);
    if (m.RangeStatus == 4) return -1;   // 4 = invalid / out of range
    return m.RangeMilliMeter;
}