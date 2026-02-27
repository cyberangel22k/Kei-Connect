/*
 * Cooling System Logic
 * Handles NTC Sensor reading via Voltage Divider and Fan Hysteresis
 */

// --- CONFIGURATION ---
const int TEMP_HIGH_THRESHOLD = 92; // Fan ON
const int TEMP_LOW_THRESHOLD  = 88; // Fan OFF
const int NUM_READINGS = 10;        // Number of samples for smoothing

// --- VARIABLES ---
int readings[NUM_READINGS];      // Array for smoothing
int readIndex = 0;               // Current position in array
long totalADC = 0;               // Running total
int averageADC = 0;              // The smoothed result

void setupCooling() {
  pinMode(PIN_FAN_RELAY, OUTPUT);
  pinMode(PIN_AC_LED, INPUT);
  pinMode(PIN_IGN_SENSE, INPUT);
  digitalWrite(PIN_FAN_RELAY, LOW); 

  // Initialize the readings array to 0
  for (int i = 0; i < NUM_READINGS; i++) {
    readings[i] = 0;
  }
}

void readCoolantTemp() {
  // 1. SMOOTHING LOGIC (Moving Average)
  // Subtract the last reading:
  totalADC = totalADC - readings[readIndex];
  // Read from the sensor:
  readings[readIndex] = analogRead(PIN_TEMP_SENSOR);
  // Add the reading to the total:
  totalADC = totalADC + readings[readIndex];
  // Advance to the next position:
  readIndex = readIndex + 1;

  if (readIndex >= NUM_READINGS) {
    readIndex = 0;
  }

  // Calculate the average:
  averageADC = totalADC / NUM_READINGS;

  // 2. CALIBRATION & CALCULATION
  /* * NOTE: Once you install this, we will use 'averageADC' to create 
   * a precise map. For now, we use a placeholder:
   */
  // currentTemp = map(averageADC, 4095, 0, 0, 150); // Dummy calibration
  
  // For the first run, let's just use the Serial Monitor to find your values:
  Serial.print("ADC Avg: ");
  Serial.print(averageADC);
}

void handleCooling() {
  // 1. IGNITION SAFETY CHECK
  // Read the ACC/IGN status from the Head Unit Red Wire
  bool ignitionOn = (digitalRead(PIN_IGN_SENSE) == HIGH);

  if (!ignitionOn) {
    if (fanActive) {
      digitalWrite(PIN_FAN_RELAY, LOW);
      fanActive = false;
      Serial.println(" -> Key Removed: Fan Forced OFF.");
    }
    return; // Stop here, do not check temperature
  }

  // 2. AC OVERRIDE 
  bool isAcOn = digitalRead(PIN_AC_LED);

  if (isAcOn) {
    if (fanActive) {
      digitalWrite(PIN_FAN_RELAY, LOW);
      fanActive = false;
      Serial.println(" -> AC Detected: ESP32 Fan Control Disengaged.");
    }
    return;
  }

  // 3. NORMAL TEMP LOGIC [cite: 19, 20]
  if (currentTemp >= TEMP_HIGH_THRESHOLD && !fanActive) {
    digitalWrite(PIN_FAN_RELAY, HIGH);
    fanActive = true;
    Serial.println(" -> Engine Hot: Fan ON");
  } 
  else if (currentTemp <= TEMP_LOW_THRESHOLD && fanActive) {
    digitalWrite(PIN_FAN_RELAY, LOW);
    fanActive = false;
    Serial.println(" -> Target Reached: Fan OFF");
  }
}