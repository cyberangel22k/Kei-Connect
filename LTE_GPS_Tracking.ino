/*
 * LTE & GPS Tracking Logic
 * Handles 4G Connection, GPS coordinates, and SMS Alerts
 */

#define TINY_GSM_MODEM_SIM7600
#define SerialAT Serial2
#define MODEM_RX 16 
#define MODEM_TX 17
#define MODEM_PWK 4
#include <TinyGsmClient.h>

TinyGsm modem(SerialAT);
TinyGsmClient client(modem);

// --- CONFIGURATION ---
const char apn[]      = "internet.dito.ph"; // Change based on your SIM (Globe/Smart)
const char res_phone[] = "+639328828437";      // Your phone number for alerts

// --- VARIABLES ---
float gpsLat = 0;
float gpsLon = 0;
float gpsSpeed = 0;
bool modemReady = false;

void wakeModem() {
  // AT+CFUN=1 brings the modem out of minimum power mode
  modem.sendAT("+CFUN=1");
  if (modem.waitResponse(5000) != 1) {
    Serial.println("Modem Wake: No response");
  }
  // Wait a few seconds to re-register on DITO network
  delay(3000); 
}

void sleepModem() {
  // AT+CFUN=0 or 4 puts the modem in low power (RF off)
  modem.sendAT("+CFUN=4");
  modem.waitResponse();
  Serial.println("Modem: Entering Low Power Mode");
}

void setupLTE() {
  pinMode(MODEM_PWK, OUTPUT);
  
  // Pulse the Power Key to wake up the module
  Serial.println("Waking up LTE Module...");
  digitalWrite(MODEM_PWK, LOW);
  delay(1000); // Hold for 1 second
  digitalWrite(MODEM_PWK, HIGH);
  delay(3000); // Wait for module to boot
  
  SerialAT.begin(115200, SERIAL_8N1, MODEM_RX, MODEM_TX);
  delay(3000);

  if (!modem.restart()) {
    Serial.println("Failed to restart modem");
    return;
  }

  Serial.println("Modem Name: " + modem.getModemName());
  
  // Enable GPS on the A7670C
  modem.sendAT("+CGNSSPWR=1"); 
  modem.waitResponse();
  
  modemReady = true;
}

void updateLocation() {
  uint8_t fixStatus = 0;
  float alt = 0, accuracy = 0;
  int vsat = 0, usat = 0;
  int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;

  // TinyGSM getGPS call
  if (modem.getGPS(&fixStatus, &gpsLat, &gpsLon, &gpsSpeed, &alt, &vsat, &usat, &accuracy, 
                   &year, &month, &day, &hour, &minute, &second)) {
    
    Serial.println("--- GPS DATA ---");
    Serial.print("Lat: "); Serial.println(gpsLat, 6);
    Serial.print("Lon: "); Serial.println(gpsLon, 6);
    Serial.print("Speed: "); Serial.print(gpsSpeed); Serial.println(" km/h");
    Serial.print("Fix Status: "); Serial.println(fixStatus);
    
    // Format the time for the log
    Serial.printf("Time: %04d-%02d-%02d %02d:%02d:%02d\n", year, month, day, hour, minute, second);
    Serial.println("----------------");
  } else {
    // If ignition is on but fix fails, usually it's a signal issue (under a roof)
    if (ignitionState) Serial.println("GPS: Searching for satellites...");
  }
}

void sendAlertSMS(String message) {
  // Check if we have a valid GPS fix before sending
  String gpsData;
  if (gpsLat != 0) {
    gpsData = "\nCoords: " + String(gpsLat, 6) + ", " + String(gpsLon, 6);
  } else {
    gpsData = "\nGPS: No Fix";
  }
  
  String fullMessage = message + gpsData + "\nBatt: " + String(batteryVoltage, 1) + "V";
  
  Serial.println("Sending SMS without links...");
  modem.sendSMS(res_phone, fullMessage);
}

void checkBattery() {
    int raw = analogRead(PIN_BATT_SENSE);
    batteryVoltage = raw * voltFactor * (12.2 / 2.2); // Formula for divider

    if (batteryVoltage < 11.8 && !ignitionState) {
        static unsigned long lastBattAlert = 0;
        if (millis() - lastBattAlert > 3600000) { // Alert only once per hour
            sendAlertSMS("LOW BATTERY: " + String(batteryVoltage, 1) + "V. Please start the engine.");
            lastBattAlert = millis();
        }
    }
}