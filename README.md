# CAN-Ethernet-Diagnostic-Gateway-for-Real-Time-Vehicle-Parameter-Monitoring-using-STM32F4

## 📌 Project Overview

The **CAN-Ethernet Diagnostic Gateway** is an embedded system designed to monitor and transmit vehicle-related parameters in real time using CAN and Ethernet communication.

The system uses two STM32F446RE microcontrollers. The first STM32 acts as a sensor node, collecting temperature and pressure data and transmitting it over the CAN bus. The second STM32 acts as an Ethernet gateway, receiving CAN messages, decoding the data, and forwarding it to a PC-based monitoring dashboard through Ethernet.

The project demonstrates embedded firmware development, CAN communication, SPI interfacing, Ethernet networking, and real-time sensor monitoring.

## 🏗️ System Architecture

```text
       SENSOR NODE (ECU1)
       STM32F446RE
             |
       +-----+------+
       |            |
     BMP280      DS18B20
       |            |
       +-----+------+
             |
       SN65HVD230
       CAN Transceiver
             |
        CAN BUS
       500 kbps
             |
       SN65HVD230
       CAN Transceiver
             |
       STM32F446RE
       GATEWAY (ECU2)
             |
          SPI
             |
          W5500
      Ethernet Module
             |
         CAT6 Cable
             |
        PC / Server
             |
       Flask Backend
             |
      Web Monitoring
        Dashboard
```

## ⚙️ Hardware Components

| Component | Purpose |
|---|---|
| STM32F446RE (ECU1) | Sensor data acquisition and CAN transmission |
| STM32F446RE (ECU2) | CAN reception and Ethernet gateway |
| BMP280 | Pressure and temperature measurement |
| DS18B20 | Digital temperature measurement |
| SN65HVD230 | CAN bus transceiver |
| W5500 | Ethernet communication using SPI |
| CAT6 Ethernet Cable | Network connectivity |

## 💻 Software & Technologies

- Programming Language: C / Embedded C
- Microcontroller: STM32F446RE
- IDE: STM32CubeIDE
- Firmware Development: STM32 HAL
- Communication Protocols: CAN, SPI, Ethernet
- Backend: Python Flask
- Frontend: Web-based monitoring dashboard
- Development Tools: Git and GitHub

## 🔄 Working Principle

### 1. ECU1 – Sensor Node (CAN Transmitter)

- STM32F446RE interfaces with BMP280 and DS18B20 sensors.
- Collects temperature and pressure readings.
- Processes the sensor data.
- Transmits the sensor information through the CAN bus using the SN65HVD230 transceiver.
- CAN communication operates at 500 kbps.

### 2. ECU2 – Diagnostic Gateway (CAN Receiver)

- Receives CAN messages from ECU1.
- Uses CAN receive interrupts to handle incoming messages.
- Extracts and decodes the received sensor parameters.
- Checks data validity and detects stale sensor data.
- Prepares the received information for Ethernet transmission.

### 3. Ethernet Communication

- The W5500 Ethernet module is interfaced with STM32F446RE using SPI.
- The gateway forwards the decoded sensor information to a PC through Ethernet.
- HTTP POST requests are used to transmit data to the Flask backend.
- Sensor data is transmitted periodically at a 2-second interval.

### 4. PC Monitoring Dashboard

- A Python Flask backend receives the transmitted data.
- The dashboard displays the received vehicle parameters.
- Enables real-time visualization of sensor information.

## ⭐ Key Features

- Dual STM32-based ECU architecture.
- CAN communication at 500 kbps.
- Sensor interfacing using BMP280 and DS18B20.
- Interrupt-based CAN message reception.
- CAN message decoding and validation.
- Stale data detection.
- CAN-to-Ethernet gateway implementation.
- SPI-based W5500 Ethernet interfacing.
- HTTP POST-based data transmission.
- Flask-based PC monitoring dashboard.

## 📁 Repository Structure

```text
CAN-Ethernet-Diagnostic-Gateway/
│
├── ECU1_Sender/
│   └── STM32 sensor node firmware
│
├── ECU2_Receiver/
│   └── STM32 CAN-Ethernet gateway firmware
│
├── app/
│   └── Flask backend and monitoring dashboard
│
├── README.md
│
├── Black_Book_CAN_Ethernet_Gateway.pdf
│
└── Screenshot.png
```

## 🔧 Getting Started

### Prerequisites

- STM32CubeIDE
- Two STM32F446RE development boards
- CAN transceiver modules (SN65HVD230)
- W5500 Ethernet module
- BMP280 and DS18B20 sensors
- Python 3
- Ethernet connection

### Firmware Setup

1. Clone this repository:

   ```bash
   git clone https://github.com/avi2393/CAN-Ethernet-Diagnostic-Gateway-for-Real-Time-Vehicle-Parameter-Monitoring-using-STM32F4.git
   ```

2. Open the `ECU1_Sender` project in STM32CubeIDE.
3. Build and flash the firmware onto the first STM32F446RE.
4. Open the `ECU2_Receiver` project.
5. Build and flash the gateway firmware onto the second STM32F446RE.
6. Connect both ECUs through the CAN bus.
7. Connect the W5500 Ethernet interface to the PC/network.

### Flask Application Setup

1. Navigate to the application directory:

   ```bash
   cd app
   ```

2. Install the required Python dependencies.

   ```bash
   pip install flask
   ```

3. Run the Flask application using its configured entry point.

4. Open the monitoring dashboard in your web browser.

## 🔐 Security Considerations

A Python-based simulation was used to evaluate additional gateway security mechanisms, including:

- CAN message ID validation.
- Data range validation.
- Message rate limiting.
- Message authentication.

These security mechanisms were evaluated in simulation and are not yet implemented in the physical hardware gateway.

## 🚀 Future Improvements

- Integration with an actual vehicle CAN network.
- Real-time vehicle speed and RPM acquisition.
- Implementation of security mechanisms in embedded firmware.
- Advanced diagnostic message handling.
- Remote monitoring and data logging.
- Over-the-Air (OTA) firmware updates.

## 🎯 Applications

- Automotive diagnostic systems.
- Vehicle parameter monitoring.
- CAN-to-Ethernet communication gateways.
- Embedded automotive networking.
- Remote sensor monitoring systems.

## 👨‍💻 Author

**Avishkar Namadev Gadhave**

B.Tech – Electronics and Telecommunication Engineering

GitHub: [avi2393](https://github.com/avi2393)
