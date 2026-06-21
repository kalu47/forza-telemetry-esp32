Display live RPM and Gear telemetry from Forza Horizon on an 8x8 LED matrix using an ESP32.

# Forza Horizon Telemetry Display (ESP32 & MAX7219)

This project uses an ESP32 microcontroller to intercept live telemetry data from the *Forza Horizon* series via your local network. It reads the current RPM and Gear data sent over UDP and visualizes it in real-time on an 8x8 LED Dot Matrix display (MAX7219). 

## 🌟 Features
* **Real-Time Gear Indicator:** Displays the current gear (Reverse, Neutral, 1-8) using custom, easy-to-read fonts.
* **Dynamic Redline Learning:** Automatically learns the maximum RPM of the current car you are driving. If the RPM stays low for 3 seconds, it resets to learn a new car.
* **RPM-Based Brightness:** The LED matrix dynamically increases in brightness as your RPM climbs closer to the redline.
* **Rev Limiter Shift Light:** When the RPM hits 97% of the learned redline, the 8x8 matrix flashes aggressively, acting as a visual shift light.

---

## 🛠 Hardware Requirements
Amazon afiliate link thanks for the support .💖 
* **[ESP32 Development Board](https://www.amazon.in/dp/B071XP56LM/ref=cm_sw_r_as_gl_api_gl_i_dl_P4BQAEKT0MBKA9FAFRBA?linkCode=ml1&tag=kalu47-21&linkId=d52c8c068fb01904344fbc330efc474b)** (NodeMCU, WROOM, etc.)
* **[MAX7219 8x8 Dot Matrix Display](https://link.amazon/B04FF0Ol4)** (FC-16 Hardware Type)
* Jumper Wires
* Breadboard 

## 🔌 Wiring Guide
Connect your MAX7219 Dot Matrix to the ESP32 using the standard hardware SPI pins:

| MAX7219 Pin | ESP32 Pin | Description |
| :--- | :--- | :--- |
| **VCC** | 5V / VIN | Power (5V recommended for MAX7219) |
| **GND** | GND | Ground |
| **DIN** | GPIO 23 | Data In (MOSI) |
| **CS** | GPIO 5 | Chip Select |
| **CLK** | GPIO 18 | Clock (SCK) |

---

## 💻 Software Prerequisites

You will need the **Arduino IDE** with the ESP32 board manager installed. Additionally, you must install the following library via the Arduino Library Manager:

* `MD_MAX72XX` by majicDesigns (For controlling the LED Matrix)

---

## 🚀 Installation & Setup

### 1. Flash the Code
1. Clone or download this repository.
2. Open the `.ino` file in the Arduino IDE.
3. Update your WiFi credentials at the top of the script:
   ```cpp
   const char* ssid = "YOUR_WIFI_SSID";
   const char* password = "YOUR_WIFI_PASSWORD";
4. Connect your ESP32, select the correct COM port, and upload the code.
5. Open the Serial Monitor (115200 baud). Once connected, the ESP32 will print its local IP address. Keep note of this IP!

### 2. Configure Forza Horizon
You need to tell the game to broadcast telemetry data to your ESP32's IP address.

1. Launch Forza Horizon (4, 5, or future titles supporting Data Out).
2. Go to Settings -> HUD and Gameplay.
3. Scroll down to the bottom and apply the following settings:
   * **Data Out:** ON
   * **Data Out IP Address:** [Your ESP32's IP Address] (e.g., 192.168.1.50)
   * **Data Out IP Port:** 5300
   * **Data Out Format:** Dash (or standard, depending on the exact byte mapping required)

---

## 🧠 How it Works Under the Hood

### Data Parsing
The ESP32 listens on UDP port `5300`. Forza sends a data packet containing various telemetry stats. The code specifically reads:
* **RPM:** Extracted from byte 16 as a float.
* **Gear:** Extracted from byte 319 as an unsigned 8-bit integer.

### Dynamic Redline Algorithm
Because different cars have different redlines (e.g., a diesel truck vs. a high-revving hypercar), the code constantly tracks the `maxSeenRPM`. 
* If the engine spins higher than the known maximum, it updates the `learnedRedline`.
* If the RPM drops below 1500 for more than 3 seconds, the system assumes you swapped cars and resets the learning algorithm.

### Bitmaps & Drawing
The matrix uses a custom `drawBitmap` function to render the gears. Because some FC-16 hardware modules rotate displays differently, the code includes a rendering loop that mirrors the columns horizontally and rotates the output 90° counter-clockwise to ensure the numbers display upright.
