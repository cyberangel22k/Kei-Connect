## 🚐 **KEI-CONNECT: Smart Suzuki DA64V Controller**
**Version 1.1** — *A modern "Hybrid" security and monitoring solution for the Suzuki Every (DA64V).*
### 🌟 Key Features
- **Smart Proximity Security:** Uses Bluetooth Low Energy (BLE) to detect your pocket tag for automatic locking/unlocking.
- **Anti-Lockout Logic:** Employs a secondary "hidden" tag to prevent the van from locking if the keys are left inside.
- **Anti-theft capability:** Sends an SMS to the owner when it detects forcefull entry and the key is not detected nearby.
- **Intelligent Cooling:** Triggers fan earlier at 92 degrees when the AC is off instead of the factory default 99 degrees. Does not interfere with the ECU parameters. Prevents battery drain from "Heat Soak" by forcing the radiator fan OFF when the ignition is removed.
- **4G LTE & GPS Tracking:** Real-time location monitoring and plain-text SMS alerts.
- **Safety & Crash Detection:** Monitors vehicle speed via VSS and uses an MPU6050 to detect high-G impacts, automatic door locking when speeding more than 20 km/h and triggering automatic door unlocking when crash is detected.
- **Battery Health Monitor:** Automatically checks battery voltage every 10 minutes while parked and alerts you if it drops below 11.8V.
### Disclaimer
***"This project involves modifying vehicle wiring. Use at your own risk."***
