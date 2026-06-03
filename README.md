# SDH Smart Campus Parking (SDH-SMART PARKING)

The **SDH Smart Campus Parking (SCP)** system is an advanced Internet of Things (IoT) solution designed to enhance campus parking efficiency and user-friendliness. By integrating real-time tracking, wireless hardware, and cloud capabilities, this system addresses common parking obstacles, allowing students to easily find, book, and secure motorcycle parking spots on campus.

For a complete breakdown of project requirements, architectural selections, and testing setups, please refer to the document named **"REPORT FINAL PROJECT IOT.docx"**.

---

## 🚀 Main Objectives
* **Optimize Space Usage:** Achieve real-time monitoring of parking spots to maximize capacity.
* **Simplify Booking:** Offer automatic and manual reservation processes via a unified system.
* **Seamless Integration:** Authenticate and update data automatically through student cards.
* **Enhance Campus Security:** Implement secure authorization mechanisms and instant status notifications.

---

## 🛠️ System Architecture & Components

The architecture bridges physical infrastructure with a cloud network dashboard using the **NodeMCU ESP8266** core controller.

| Component | Hardware Model | IoT Classification | Core Functionality |
| :--- | :--- | :--- | :--- |
| **Microcontroller** | NodeMCU ESP8266 | Gateway | Processes sensor data, handles built-in 2.4 GHz Wi-Fi connectivity, and executes actuator routines. |
| **Authentication** | MFRC522 RFID Sensor | Sensors | Reads unique ID tags embedded in student IDs to authenticate users and check bookings. |
| **Vehicle Detection** | IR Infrared Range Finder | Sensors | Detects motorcycle presence inside the designated parking bay. |
| **Barrier Gate** | Servo Motor | Actuators | Rotates physically to control entrance barrier positioning ($0^\circ$ for open, $170^\circ$ for closed). |
| **Status Indicators** | Green, Yellow, & Red LEDs | Actuators | Emits visual system statuses (Available, Reserved/Booked, and Occupied). |

---

## 💻 Circuit Pin Mapping

Connect your hardware components to the NodeMCU board according to the following definitions found in the firmware:

* **MFRC522 RFID Reader:**
  * `SDA (SS)` $\rightarrow$ **D4** (GPIO2)
  * `RST` $\rightarrow$ **D3** (GPIO0)
  * *(Standard hardware SPI connections apply: SCK $\rightarrow$ D5, MISO $\rightarrow$ D6, MOSI $\rightarrow$ D7)*
* **Actuators & Sensors:**
  * **Servo Motor PWM Signal:** $\rightarrow$ **D8** (GPIO15)
  * **Green LED:** $\rightarrow$ **D1** (GPIO5)
  * **Red LED:** $\rightarrow$ **D2** (GPIO4)
  * **Yellow LED:** $\rightarrow$ **D0** (GPIO16)
  * **IR Obstacle Sensor (Analog Out):** $\rightarrow$ **A0** (Analog Input Pin)

---

## ⚙️ Core System Logic

1. **Initialization:** The system spins up the RFID module, sets up the servo to closed ($170^\circ$), and turns on the local **Green LED** to show the bay is vacant.
2. **The Booking/Entry Event:** 
   * A student taps their card on the RFID reader. 
   * The NodeMCU scans the verification state.
   * The **Yellow LED** activates (Spot Reserved), the servo opens the gate to $0^\circ$, and an internal timer keeps track of the booking duration.
3. **Occupancy Monitoring:** Once the vehicle drives through, the **IR Sensor** validates the entrance. The yellow LED shuts off, the **Red LED** fires up (Bay Occupied), and the gate lowers securely.
4. **Grace Period & Expiration Handling:** If a user reserves a spot but does not park within the allotted slot window (simulated at 25 seconds for prototyping), the system triggers a warning notification, flashes the yellow LED for 5 seconds as a warning, resets variables, opens up availability, and illuminates the Green LED once more.

---

## ☁️ Blynk Cloud Integration

The platform is integrated with **Blynk Cloud**, allowing real-time parameter configuration, historical visualization, and remote interface interactions.

### Virtual Datastreams Configured:
* **`V0` (String / Text Display):** Broadcasts dynamic serial print readouts to user mobile applications (e.g., *"Spot booked"*, *"Gate opened"*, *"Booking expired. Spot available"* ).
* **`V1` (Integer):** Mimics the physical **Green LED** state (Value `1` = Available).
* **`V2` (Integer):** Mimics the physical **Yellow LED** state (Value `1` = Reserved).
* **`V3` (Integer):** Mimics the physical **Red LED** state (Value `1` = Occupied).

---

## 🛠️ Firmware Installation Guide

### Prerequisites
1. Download and install the latest **Arduino IDE**.
2. Add the ESP8266 Board Manager URL inside your IDE preferences:
   `http://arduino.esp8266.com/stable/package_esp8266com_index.json`
3. Download the following libraries through the Arduino Library Manager:
   * `Blynk` 
   * `MFRC522` 
   * `Servo` *(Built-in / ESP8266 Native library wrapper)*

### Step-by-Step Deployment
1. Set up your mobile template profile via the Android Google Play Store or iOS App Store version of the **Blynk IoT** app.
2. Copy your distinct developer configuration parameters generated inside your Blynk Web Dashboard console.
3. Replace the placeholder definitions at the top of the sketch source file:
```cpp
   #define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID_HERE"
   #define BLYNK_TEMPLATE_NAME "YOUR_TEMPLATE_NAME_HERE"
   #define BLYNK_AUTH_TOKEN "YOUR_AUTH_TOKEN_HERE"
```
4. Modify the network configuration blocks to match your on-site router parameters:
```C++
   const char* ssid = "YOUR_WIFI_SSID";
   const char* pass = "YOUR_WIFI_PASSWORD";
```
5. Select NodeMCU 1.0 (ESP-12E Module) under Tools -> Board, choose your system's active COM serial port interface, and click Upload.
