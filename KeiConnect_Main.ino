/*
 * KEI-CONNECT (Suzuki DA64V Smart Controller)
 * Version: 1.1
 */

// 1. Global Variables & Pin Definitions
float currentTemp = 0.0;
float vehicleSpeed = 0.0;
float batteryVoltage = 0.0;
const float voltFactor = 0.0042;
bool doorLockedState = true; 
bool keyInPocket = false;
int keyRSSI = -100;
int vanRSSI = -100;
bool isAcOn = false;
bool fanActive = false;
bool ignitionState = false;

#include <NimBLEDevice.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

// Pin Assignments
#define PIN_IGN_SENSE 2
#define PIN_FAN_RELAY 25
#define PIN_LOCK_RELAY 26
#define PIN_UNLOCK_RELAY 27
#define PIN_TEMP_SENSOR 32
#define PIN_AC_LED 33
#define PIN_DOOR_SENSE 34
#define PIN_VSS 35
#define PIN_BATT_SENSE 36


// 2. Forward Declarations 
void sendAlertSMS(String message);
void setupCooling();
void readCoolantTemp();
void handleCooling();
void setupSafety();
void calculateSpeed();
void checkCrash();
void setupLTE();
void updateLocation();
void setupSecurity();
void handleSecurity();
void triggerLock();
void triggerUnlock();

void setup() {
  Serial.begin(115200);
  Wire.begin();
  pinMode(PIN_IGN_SENSE, INPUT);

  // Call the initialization functions from each tab
  setupCooling(); 
  setupSafety();
  setupSecurity();
  setupLTE();

  Serial.println("--- KEI-CONNECT ONLINE ---");
}

void loop() {
  // Update global ignition state
  ignitionState = (digitalRead(PIN_IGN_SENSE) == HIGH);

  // ALWAYS RUN (Security must stay active)
  handleSecurity(); 

  // CONDITIONAL RUN (Only if key is in ACC/ON)
  if (ignitionState) {
    handleCooling();      // Keeps engine safe while driving
    updateLocation();    // Track movement and speed
    calculateSpeed();     // Processes VSS pulses 
    checkCrash();         // Processes MPU6050 accelerometer data
  } else {
    // Optional: Add logic here to run once every 10 minutes 
    // to send a "Parked" heartbeat SMS or check battery voltage.
  }
  
  delay(10); // Small stability delay
}