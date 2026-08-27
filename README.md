# GPS/GSM-Based Real-Time Tracking System

A portable embedded tracking system for real-time GPS location acquisition and transmission via GSM/SMS and GPRS/HTTP protocols, featuring offline data buffering and automatic recovery.

---

## 📌 Overview

This project implements a battery-powered GPS tracking device with:

- Real-time GPS coordinate acquisition
- Location transmission via GPRS/HTTP and SMS
- Offline data storage in external EEPROM
- Automatic data recovery after network restoration
- Remote command handling via SMS

---

## 🏗️ System Architecture
<img width="599" height="219" alt="BlockDiagram" src="https://github.com/user-attachments/assets/667703fc-255f-4a76-81b7-75e92bbfd768" />

text

---

## 🔧 Hardware Components

| Component | Model | Function |
|-----------|-------|----------|
| Microcontroller | STM32G0 | Main control & processing |
| GPS Receiver | NEO-6M | Position acquisition (UART) |
| GSM/GPRS Module | SIM800L | Wireless communication (UART) |
| External Memory | AT24C512C | Offline data storage (I²C) |
| Battery Charger | TP5100 | Rechargeable battery management |
| Voltage Regulator | AMS1117 | 3.3V regulation |
<img width="472" height="332" alt="PCB" src="https://github.com/user-attachments/assets/a2210645-438e-4c59-baea-dbb0ffd971dd" />

---

## 📡 Communication Interfaces

| Interface | Connection | Purpose |
|-----------|------------|---------|
| UART | STM32G0 ↔ NEO-6M | GPS data |
| UART | STM32G0 ↔ SIM800L | GSM/GPRS control |
| I²C | STM32G0 ↔ AT24C512C | EEPROM access |
| GPRS/HTTP | SIM800L ↔ Server | Location transmission |
| SMS | SIM800L ↔ User | Alerts & commands |

---

## 💻 Firmware Logic

### Main Operational Flow
Start
│
▼
Acquire GPS Position
│
▼
Position Available? ──No──◄ Retry
│
▼ Yes
Transmit via GPRS/HTTP
│
▼
Success? ──No──◄ Store in EEPROM + Send SMS Alert
│ │
▼ Yes ▼
Check Stored Data Retry Connection
│ │
▼ ▼
Transmit Buffered Data Connection Restored
│ │
▼ ▼
Continue Transmit Stored Data

text

### Offline Data Handling

When Internet is unavailable:
1. Store location + timestamp in EEPROM
2. Send SMS notification to user
3. Continue acquiring new positions
4. Auto-transmit buffered data when connection restored

**Stored Data Format:** Device ID | Latitude | Longitude | Timestamp

---

## 🧪 Testing Results

| Test Scenario | Result |
|---------------|--------|
| GPS coordinate acquisition | ✅ Successful |
| GPRS/HTTP data transmission | ✅ Successful |
| SMS notification delivery | ✅ Successful |
| Offline data storage | ✅ Successful |
| Automatic recovery | ✅ Successful |
| Battery operation | ✅ Successful |

**Example Transmitted Data:**
Device ID: 12321
Latitude: 35.6xxx° N
Longitude: 51.3xxx° E
Timestamp: 2024-01-15 14:30:00

text

---

## ⚡ Power Management

- STM32G0 low-power modes
- Separate power rails for each module
- 3.3V regulated supply for MCU & EEPROM

**Optimization Opportunities:**
- GPS duty cycling
- GSM power control
- Adaptive update intervals
- Deeper sleep modes

---

## 🛠️ Technologies Used

| Category | Technologies |
|----------|--------------|
| **Microcontroller** | STM32G0, Embedded C, STM32 HAL |
| **Communication** | UART, I²C, GSM, GPRS, HTTP, SMS |
| **Positioning** | GPS, NEO-6M |
| **Memory** | I²C EEPROM, AT24C512C |
| **Hardware** | Custom PCB, TP5100, AMS1117 |

---

## 🚀 Future Improvements

- **MCU-GSM Integration**: Use programmable GSM modules to reduce PCB size and cost
- **Advanced Power Optimization**: Duty cycling, event-driven wake-up
- **Web Dashboard**: Real-time tracking UI with historical data visualization

---

## 👤 Author

**Ali Fallahnejad Tafti**  
*Academic Project - Embedded Systems & IoT*
