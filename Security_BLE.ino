/*
 * Security & BLE Logic - Dual Tag & Anti-Lockout with Walk-Away Auto-Lock
 */

#include <NimBLEDevice.h>
#include <NimBLEScan.h>

// --- CONFIGURATION ---
const char* TAG_KEY_MAC    = "49:68:CB:87:C3:AA"; // The tag in your pocket
const char* TAG_VAN_MAC    = "4E:79:19:FB:36:29"; // The tag hidden in the dash
const int RSSI_THRESHOLD   = -65; // Signal strength considered "Inside the Van"

// --- VARIABLES ---
bool keyLeftInVan = false;
unsigned long lastSeenKey = 0;
const int TAG_TIMEOUT = 10000; 
unsigned long lastKeyTime = 0;
const int WALK_AWAY_TIMEOUT = 30000; // 30 seconds after losing signal
bool walkAwayArmed = false;

class MyAdvertisedDeviceCallbacks : public NimBLEScanCallbacks {
public:
    // This remains onResult in the current version
    void onResult(NimBLEAdvertisedDevice* advertisedDevice) {
        String addr = advertisedDevice->getAddress().toString().c_str();
        int rssi = advertisedDevice->getRSSI();

        if (addr == TAG_KEY_MAC) {
            keyRSSI = rssi;
            keyInPocket = true;
            lastSeenKey = millis();
        } else if (addr == TAG_VAN_MAC) {
            vanRSSI = rssi;
        }
    }
};

void setupSecurity() {
  pinMode(PIN_LOCK_RELAY, OUTPUT);
  pinMode(PIN_UNLOCK_RELAY, OUTPUT);
  pinMode(PIN_DOOR_SENSE, INPUT_PULLUP);

  NimBLEDevice::init("Kei-Connect-Van");
  NimBLEScan* pNimBLEScan = NimBLEDevice::getScan();
  
  pNimBLEScan->setScanCallbacks(new MyAdvertisedDeviceCallbacks(), false);
  pNimBLEScan->setActiveScan(true);
  pNimBLEScan->setInterval(45);
  pNimBLEScan->setWindow(15);
  pNimBLEScan->start(0, false, true); 
}

void handleSecurity() {
    bool domeSignalActive = (digitalRead(PIN_DOOR_SENSE) == LOW);

    // 1. PARKED INTRUSION ALERT (Only if ignition is OFF)
    if (domeSignalActive && !keyInPocket && !ignitionState) {
        static unsigned long lastAlertTime = 0;
        if (millis() - lastAlertTime > 120000) { 
            wakeModem(); 
            updateLocation(); 
            sendAlertSMS("ALARM: Unauthorized door entry detected while parked!");
            lastAlertTime = millis();
        }
    }

    // 2. REGULAR MAINTENANCE (Runs every few minutes when parked)
    static unsigned long lastHealthCheck = 0;
    if (millis() - lastHealthCheck > 600000) { // Every 10 mins
        checkBattery();
        lastHealthCheck = millis();
    }

    // 3. STATE SYNC (Fob/Manual Entry)
    if (domeSignalActive && keyInPocket) {
        doorLockedState = false;
    }

    // 4. SPEED LOCK (Driving safety)
    if (ignitionState && vehicleSpeed > 20 && !doorLockedState) {
        triggerLock();
        doorLockedState = true;
    }

    // 5. WALK-AWAY AUTO LOCK
    bool keysInsideVan = (keyRSSI > RSSI_THRESHOLD && vanRSSI > RSSI_THRESHOLD);
    if (vehicleSpeed == 0 && !keysInsideVan && !keyInPocket && !doorLockedState) {
        if (lastSeenKey > 0 && (millis() - lastSeenKey > WALK_AWAY_TIMEOUT)) {
            triggerLock();
            doorLockedState = true;
            Serial.println("Security: Walk-away lock triggered.");
        }
    }
}

void triggerLock() { 
  digitalWrite(PIN_LOCK_RELAY, HIGH); delay(500); digitalWrite(PIN_LOCK_RELAY, LOW); 
}
void triggerUnlock() { 
  digitalWrite(PIN_UNLOCK_RELAY, HIGH); delay(500); digitalWrite(PIN_UNLOCK_RELAY, LOW); 
}