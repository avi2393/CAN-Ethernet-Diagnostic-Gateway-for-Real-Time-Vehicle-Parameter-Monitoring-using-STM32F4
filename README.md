<img width="941" height="617" alt="image" src="https://github.com/user-attachments/assets/5449503f-2e28-47bb-b53c-a95a0e21a5ba" /># CAN-Ethernet Diagnostic Gateway for Real-Time Vehicle Parameter Monitoring using STM32F4

## 📌 Project Overview

The **CAN-Ethernet Diagnostic Gateway** carries vehicle-type signals from a CAN bus to a PC web dashboard over Ethernet. It follows one reading from a sensor, over CAN, through a gateway microcontroller, and onto a browser.

The system uses two **STM32F446RE (NUCLEO-F446RE)** boards:

- **ECU1 (transmitter node)** reads temperature and pressure from a BMP280, temperature from a DS18B20, and a manually adjusted speed and RPM input. It sends them as standard 11-bit CAN frames at 500 kbit/s.
- **ECU2 (gateway node)** receives the frames in an interrupt, decodes them, marks stale values, and every 2 s sends the latest values as a JSON body in an HTTP POST request to a Flask server on a PC.

The STM32F446RE has **no built-in Ethernet MAC**, so the gateway uses a **W5500** SPI module, which handles ARP, IP and TCP in hardware.

> **Prototype status:** the project is a monitor-only prototype. Speed and RPM are adjusted by hand (not read from a vehicle), and the security mechanisms are evaluated **in simulation only**, not on the STM32 hardware. See [Scope and Limitations](#-scope-and-limitations).

*B.Tech final-year project, Department of E&TC Engineering, Vishwakarma Institute of Information Technology (VIIT), Pune. Academic year 2026–2027.*

## 🏗️ System Architecture

```text
   Sensors: BMP280 (I2C) | DS18B20 (1-Wire) | Speed & RPM input (manual)
                              |
                    ECU1 – STM32F446RE
                       (CAN1, 500 kbit/s)
                              |
                       SN65HVD230
                              |
                CAN BUS (CANH/CANL, 120 Ω at both ends)
                              |
                       SN65HVD230
                              |
                    ECU2 – STM32F446RE
              (CAN1 RX interrupt, SPI1, USART2 debug)
                              |
                             SPI
                              |
                    W5500 Ethernet module
                              |
                      Ethernet cable
                              |
                 PC (192.168.50.1:5000)
                              |
                     Flask backend + 
                   web monitoring dashboard
```

**End-to-end data flow**

1. ECU1 reads the BMP280, DS18B20 and speed/RPM input.
2. Values are scaled to integers and packed little-endian.
3. The CAN peripheral arbitrates and transmits the frame.
4. ECU2's transceiver and CAN peripheral check the CRC, apply the acceptance filter and raise an RX interrupt.
5. The interrupt routine decodes the signal and stores it with a local timestamp.
6. Every 2 s the main loop copies the latest values, marks fields older than 5 s as stale and builds the JSON message.
7. The firmware opens a TCP socket through the W5500, sends the HTTP POST and closes the socket.
8. The Flask server stores the values and the dashboard displays them.

## ⚙️ Hardware Components

| Component | Purpose |
|---|---|
| NUCLEO-F446RE (ECU1) | Sensor acquisition and CAN transmission |
| NUCLEO-F446RE (ECU2) | CAN reception and Ethernet gateway |
| BMP280 | Pressure and temperature (I2C) |
| DS18B20 | Digital temperature (1-Wire) |
| Potentiometer / manual input (PA0) | Manually adjusted speed and RPM |
| SN65HVD230 (×2) | 3.3 V CAN transceivers |
| W5500 module | Hardware TCP/IP Ethernet over SPI |
| 120 Ω resistors (×2) | CAN bus termination, one at each end |
| Ethernet cable | Direct link between W5500 and PC |

### Pin Assignment

| Function | ECU1 (Transmitter) | ECU2 (Gateway) |
|---|---|---|
| CAN1 RX / TX | PA11 / PA12 | PA11 / PA12 |
| I2C SCL / SDA (BMP280) | PB8 / PB9 | – |
| 1-Wire (DS18B20) | PB0 | – |
| Speed and RPM input | PA0 | – |
| SPI1 SCK / MISO / MOSI (W5500) | – | PB3 / PB4 / PB5 |
| W5500 chip select / reset | – | PB6 / PC7 |
| USART2 TX / RX (debug) | – | PA2 / PA3 |

> All signals are 3.3 V. The CAN transceiver must be a 3.3 V part, and the two boards must share a common ground. With power off, a multimeter across CANH and CANL should read about 60 Ω.

## 📡 CAN Configuration

| Parameter | Value |
|---|---|
| Bit rate | 500 kbit/s |
| CAN clock (PCLK1) | 45 MHz |
| Prescaler | 18 |
| Time quanta per bit | 5 (1 sync + BS1 + BS2) |
| BS1 / BS2 | 2 TQ / 2 TQ |
| Frame format | Standard, 11-bit identifier |
| Mode | Normal, receive FIFO 0, interrupt-driven |
| Transmit period (ECU1) | 1 s |

Bit rate = 45 MHz / (18 × 5) = 500 kbit/s.

### CAN Message Definitions

All multi-byte values are **little-endian**.

| ID | Signal | Bytes | Type | Scale / Unit | DLC | Source |
|---|---|---|---|---|---|---|
| 0x100 | Temperature | 0–1 | int16 | 0.01 °C | 6 | BMP280 |
| 0x100 | Pressure | 2–5 | uint32 | 1 Pa | 6 | BMP280 |
| 0x101 | Temperature | 0–1 | int16 | 0.01 °C | 2 | DS18B20 |
| 0x102 | Speed | 0–1 | int16 | 0.1 km/h | 4 | Manual input |
| 0x102 | RPM | 2–3 | uint16 | 1 RPM | 4 | Manual input |

Encoding example: `0x100` with 27.56 °C and 937.44 hPa → integers 2756 and 93744 → bytes `C4 0A 30 6E 01 00`.

## 🌐 Ethernet and Network Configuration

| Parameter | Value |
|---|---|
| W5500 (gateway) IP | 192.168.50.2 |
| PC adapter / server IP | 192.168.50.1 |
| Subnet mask | 255.255.255.0 |
| Server TCP port | 5000 |
| Endpoint | `POST /data` |
| Body | JSON |
| Send period | 2000 ms |

Example of the server log and parsed values:

```text
192.168.50.2 - - [30/Oct/2026 02:45:19] "POST /data HTTP/1.1" 200 -
[02:45:21] temp=29.55 press=937.45 ds=27.5 speed=59.5 rpm=444.0
```

## 🔄 Working Principle

### ECU1 – Sensor Node (CAN Transmitter)
- Reads the BMP280 over I2C and applies the manufacturer's compensation formulas.
- Reads the DS18B20 over 1-Wire (12-bit, converted to 0.01 °C).
- Accepts a manually adjusted speed and RPM input.
- Packs values little-endian and transmits frames `0x100`, `0x101` and `0x102` every 1 s.

### ECU2 – Diagnostic Gateway (CAN Receiver and Ethernet Client)
- Receives frames through the CAN RX FIFO0 interrupt, which is kept short and never blocks on the network.
- Checks that the identifier and DLC match what is expected, decodes the signal and stores it with a local timestamp.
- Every 2 s, copies the latest values (interrupts briefly disabled), marks any value older than **5 s as stale**, and builds the JSON message.
- Opens a TCP socket through the W5500, sends `POST /data`, then closes the socket.
- Prints decoded values and events on USART2 for debugging.

### PC Monitoring Dashboard
- A Python **Flask** backend listens on TCP port 5000 and accepts the POST requests.
- The dashboard shows gauges (engine temperature, vehicle speed, wheel RPM), pressure and intake temperature panels, a multi-series history plot, and a system panel with gateway IP, link uptime, update rate and packet count.
- The server must listen on all interfaces (`0.0.0.0`) and the PC firewall must allow inbound TCP on port 5000, otherwise the W5500 cannot connect.

## ⭐ Key Features

- Dual STM32F446RE architecture (sensor node + gateway node).
- CAN at 500 kbit/s with three standard frames (`0x100`, `0x101`, `0x102`).
- BMP280 (I2C) and DS18B20 (1-Wire) sensor interfacing.
- Interrupt-based CAN reception with ID and DLC checking.
- Little-endian decoding with signed temperature handling.
- Stale-data detection (values older than 5 s).
- W5500 hardware TCP/IP over SPI, for an MCU without an Ethernet MAC.
- HTTP POST of JSON data every 2 s.
- Flask dashboard with gauges, history plot, packet counter and uptime.
- Host-side simulation of a layered gateway security policy.

## ✅ Results

| Item | Result | Basis |
|---|---|---|
| CAN bit rate | 500 kbit/s | Firmware configuration |
| W5500 version register | 0x04 read successfully | Measured |
| Server response | HTTP 200 for repeated `POST /data` about 2 s apart | Server log |
| Packets at capture | 407 after 14 min 13 s uptime | Dashboard |
| Dashboard values at capture | 27.5 °C, 60 km/h, 444 RPM, 937.5 hPa | Dashboard |
| Recovery test | Ethernet re-initialisation successful, POST resumed | Measured |

At one request every 2 s, 853 s of uptime would give about 426 requests, and the dashboard counted 407. The capture cannot tell whether the counter started late or some intervals were lost; a loss figure needs counters on both the gateway and the server.

<img width="941" height="617" alt="image" src="https://github.com/user-attachments/assets/a7103c59-58c3-4c68-bcb4-030cdd94b694" />


### CAN Bus Load (calculated, not measured)

For an assumed profile of 305 frames/s with 8 data bytes each, the load is 6.77 % nominal and 8.24 % worst case at 500 kbit/s. For the prototype's own three-signal set (30 frames/s), the load is about 0.47 % nominal and 0.57 % worst case.

## 🔐 Security Analysis (Simulation Only)

A Python model on a PC mirrors a proposed three-layer gateway policy and processes a synthetic 60 s trace with **1,800 legitimate** and **1,500 attack** messages in six classes: unknown ID, wrong length, out-of-range payload, replay, spoof without key, and flood on `0x100`.

| Layer | Checks | Precision | Recall | F1 | FPR |
|---|---|---|---|---|---|
| L1 | ID allow-list and DLC check | 1.000 | 0.133 | 0.235 | 0.0 % |
| L2 | L1 + range check + rate limit (3 frames / 100 ms per ID) | 0.918 | 0.882 | 0.900 | 6.6 % |
| L3 | L2 + 32-bit truncated HMAC-SHA256 tag + freshness counter | 0.927 | 1.000 | 0.962 | 6.6 % |

Authentication roughly doubles the modelled bus load of the three-signal set, from 0.47 % to 1.04 %.

> These results come from simulation on a synthetic trace. **They were not measured on the STM32 hardware, and none of these mechanisms are implemented in the physical gateway firmware.** The simulation assumes the attacker does not hold the key, and RAM, flash and CPU cost were not evaluated.

## ⚠️ Scope and Limitations

- Speed and RPM are **manually adjusted**, not measured from a vehicle or wheel sensor.
- Dashboard panels such as fuel level, battery voltage and trip data may come from the dashboard model and are not live sensor measurements.
- The prototype is **monitor-only** and has no connection to a real vehicle, inverter, battery pack or actuator.
- The gateway opens a new TCP connection per request and waits a fixed time instead of parsing the HTTP reply.
- There is no authentication or TLS on the Ethernet link, so anyone on the local network who can reach port 5000 could send false telemetry.
- The 2 s interval suits monitoring and is far too slow for closed-loop control.
- Long-duration tests, latency distributions and packet-loss statistics were not performed.

## 📁 Repository Structure

```text
CAN-Ethernet-Diagnostic-Gateway/
│
├── ECU1_Sender/
│   └── STM32 sensor node firmware (STM32CubeIDE project)
│
├── ECU2_Receiver/
│   └── STM32 CAN-Ethernet gateway firmware (STM32CubeIDE project)
│
├── app/
│   └── Flask backend and monitoring dashboard
│
├── .metadata/
│   └── STM32CubeIDE workspace metadata (not required to build)
│
├── README.md
│
├── Black_Book_CAN_Ethernet_Gateway.docx (1).pdf
│   └── Full project report
│
└── Screenshot 2026-08-18 114749.png
```

## 🔧 Getting Started

### Prerequisites

- STM32CubeIDE
- Two NUCLEO-F446RE boards
- Two SN65HVD230 CAN transceiver modules and two 120 Ω resistors
- W5500 Ethernet module
- BMP280 and DS18B20 sensors
- Python 3 and `pip`
- Ethernet cable and a PC with an Ethernet port

### Firmware Setup

1. Clone this repository:

   ```bash
   git clone https://github.com/avi2393/CAN-Ethernet-Diagnostic-Gateway-for-Real-Time-Vehicle-Parameter-Monitoring-using-STM32F4.git
   ```

2. Open the `ECU1_Sender` project in STM32CubeIDE, then build and flash it onto the first board.
3. Open the `ECU2_Receiver` project, then build and flash it onto the second board.
4. Wire the CAN bus: CANH to CANH, CANL to CANL, common ground, with 120 Ω at each end (check whether your transceiver module already has a termination resistor).
5. Wire the W5500 to SPI1 of ECU2 as listed in the pin table, with a short, well-decoupled 3.3 V supply.
6. Connect the W5500 to the PC with an Ethernet cable.

### PC Network Setup

1. Set the PC Ethernet adapter to a static address: IP `192.168.50.1`, mask `255.255.255.0`.
2. Allow inbound TCP port 5000 in the PC firewall.

The W5500 is configured in firmware as `192.168.50.2`.

### Flask Application Setup

1. Navigate to the application directory:

   ```bash
   cd app
   ```

2. Install the dependencies:

   ```bash
   pip install flask
   ```

3. Run the server (the entry file name may differ in your `app/` folder):

   ```bash
   python app.py
   ```

   The server must listen on `0.0.0.0:5000` so the W5500 can reach it.

4. Open the dashboard in a browser at `http://localhost:5000`.
5. Power on both boards. Packets should start arriving every 2 s, and the server log should show `POST /data ... 200`.

### Troubleshooting

| Symptom | Likely cause |
|---|---|
| W5500 version register is wrong or missing | SPI wiring or supply problem |
| Version correct but no server log entries | IP/subnet mismatch, firewall, or server bound to loopback only |
| No CAN frames on ECU2 | Termination (expect about 60 Ω), wiring, or mismatched bit timing |
| Transmitter error counters rise | Normal until ECU2 is on the bus to acknowledge frames |

## 🚀 Future Improvements

- HTTP reply parsing with bounded timeouts and growing retry delay.
- Authenticated Ethernet link (device identity, JSON validation, TLS or signed messages).
- CAN-side allow-list and plausibility checks (L1/L2) in firmware, starting in alert-only mode.
- Message authentication and freshness on CAN, with measured bus load, CPU and response time.
- Hardware validation of the security results on an isolated CAN bench.
- Measured end-to-end delay and packet loss over long runs.
- More signals and nodes, so arbitration and error counters work under real competition.
- Persistent TCP connection or MQTT.
- CAN FD and a microcontroller with a built-in Ethernet MAC.
- Interrupt-safe queues, RTOS and watchdog.
- Integration with a real vehicle CAN network, with real speed and RPM acquisition.

## 🎯 Applications

- Vehicle diagnostics and telematics.
- Electric vehicle monitoring.
- Industrial machine monitoring.
- IoT edge gateways (CAN to cloud).
- Security test bench for CAN filters, rate limits and authentication.
- Education and embedded networking test benches.

## 📚 Documentation

The full project report (Black Book) is included in this repository: [Black_Book_CAN_Ethernet_Gateway.docx (1).pdf](Black_Book_CAN_Ethernet_Gateway.docx%20%281%29.pdf). Each result in it is labelled as measured, calculated or simulated.


👨‍💻 Author

Avishkar Namadev Gadhave

B.Tech – Electronics and Telecommunication Engineering

GitHub: avi2393
