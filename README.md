# ResQRide – Smart Helmet Device

## About the Project

ResQRide is an IoT-based Smart Helmet Device designed to detect potential road accidents and notify emergency contacts through SMS alerts and emergency calls. It aims to reduce delays in emergency communication and help riders receive timely assistance.

## Key Features

- **Accident Detection:** Detects potential accidents using motion sensors.
- **Emergency Cancellation:** Allows the rider to cancel false accident alerts.
- **Emergency SMS Alerts:** Sends accident notifications to registered emergency contacts.
- **Emergency Calling:** Initiates an emergency call to notify contacts.

## Hardware Components

- ESP32
- MPU6050 Accelerometer and Gyroscope
- NEO-6M GPS Module
- SIM800L GSM Module
- 18650 Battery
- TP4056 Charging Module
- 3.3V Voltage Regulator

## Working Prototype

<img src="assets/prototype.jpeg" width="300" alt="ResQRide Prototype">


## Project Demonstration

### Full Working Demonstration

## Project Demonstration

[▶ Watch the Full Working Demonstration](https://arpita-pa.github.io/ResQRide/demo.html)


### Additional Video

https://github.com/user-attachments/assets/e632d1ee-a35c-439f-8955-5ec1cc233a51



### Emergency Incoming Call

<img src="assets/incoming-call.jpeg" width="300" alt="Emergency Incoming Call">


### Emergency SMS Alert

<img src="assets/sms-alert.jpeg" width="300" alt="Emergency SMS Alert">

*Note: GPS integration was attempted, but the GPS module was defective during testing. Therefore, the SMS indicates that a GPS fix is unavailable.*

## Source Code

The Arduino source code is available in `ResQRide.ino`.

## Future Scope

- Functional GPS-based location sharing.
- Dedicated mobile application.
- Improved accident detection accuracy.
- Integration with hospitals and emergency services.