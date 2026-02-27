/*
 * Safety & Sensors Logic
 * Handles VSS Speed Pulses and MPU6050 Crash Detection
 */

// --- CONFIGURATION ---
const float CRASH_THRESHOLD = 5.0;  // G-force threshold (Adjust after testing)

// --- VARIABLES ---
Adafruit_MPU6050 mpu;
volatile int pulseCount = 0;
unsigned long lastSpeedCheck = 0;

// Interrupt Service Routine (ISR) - Runs every time a pulse hits PIN_VSS
void IRAM_ATTR handleVSS() {
  pulseCount++;
}

void setupSafety() {
  pinMode(PIN_VSS, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_VSS), handleVSS, RISING);

  if (!mpu.begin()) {
    Serial.println("Failed to find MPU6050 chip");
  }
  
  // Set MPU range to 8G for better crash resolution
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
}

void calculateSpeed() {
  unsigned long now = millis();
  if (now - lastSpeedCheck >= 1000) { // Calculate every 1 second
    
    // Simple math: (Pulses per second / Factor) = KM/H
    // For many Suzukis, 4 pulses = 1 meter, but we will calibrate this.
    vehicleSpeed = pulseCount * 0.9; // Example multiplier
    
    pulseCount = 0; // Reset for next second
    lastSpeedCheck = now;
    
    Serial.print("Speed: ");
    Serial.print(vehicleSpeed);
    Serial.println(" km/h");
  }
}

void checkCrash() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float totalG = sqrt(pow(a.acceleration.x, 2) + 
                      pow(a.acceleration.y, 2) + 
                      pow(a.acceleration.z, 2)) / 9.8;

  if (totalG > CRASH_THRESHOLD) {
    Serial.println("!!! CRASH DETECTED !!!");
    
    // 1. IMMEDIATELY UNLOCK DOORS
    triggerUnlock(); 
    doorLockedState = false;

    // 2. SEND EMERGENCY SMS
    sendAlertSMS("CRASH DETECTED! Need assistance.");
    
    // 3. Optional: Halt system to prevent relay flapping
    while(true) { 
        delay(1000); // Stay in this state until manual reset
    }
  }
}