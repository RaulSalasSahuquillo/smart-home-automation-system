# `smart-home-automation-system`

> *"Why open doors manually when you can write 200 lines of non-blocking C++ to do it for you?"*
> `[OK] Sonar pinging...`
> `[OK] PIR armed.`
> `[OK] Servo locked.`

An automated garage gate and perimeter security system built on **Arduino**. It uses a strict non-blocking asynchronous architecture (`millis()` instead of `delay()`) to manage an OLED UI, distance pings, motion detection, and a dual-mode operational cycle simultaneously.

---

### `/usr/bin/specs`

* **Core Architecture:** 100% Asynchronous execution loop (Zero lag, no blocking `delay()`).
* **Display:** Live telemetry rendering on an SSD1306 OLED screen (128x64 px).
* **Power Management/Logic:** Auto-switching simulated 60-second Day/Night environments.

---

### `/dev/hardware_mapping`

| Component | Arduino Pin | Function |
|--- |--- |--- |
| **Servo Motor** | `Pin 3` | Actuates the physical gate (0° Closed / 90° Open) |
| **PIR Motion Sensor** | `Pin 4` | Detects intruders during Night Mode |
| **Security Light (LED)** | `Pin 5` | Dim courtesy light / Flashing intruder strobe |
| **Alarm Buzzer** | `Pin 6` | Fires a 1kHz audio frequency alert |
| **Ultrasonic Sensor (Trig)** | `Pin 9` | Sends high-frequency sound pulses |
| **Ultrasonic Sensor (Echo)** | `Pin 10` | Measures time-of-flight bounce |
| **Manual Override Button** | `Pin 13` | Triggers `INPUT_PULLUP` 10-second night access |
| **OLED Screen** | `I2C (0x3C)` | System UI layout and telemetry data |

> *Be careful! These components that I used for the product were from keyestudio, which most of them include an internal resistors, so in the schematic I didn't include them. Make sure you use them if your components don't have internal ones.*

---

### `/sbin/operational_modes`

The system alters its kernel logic based on a simulated environmental cycle:

#### `DAY_MODE`
* The gate acts as an automatic portal. If an object drops within `15cm` of the ultrasonic sonar, the servo instantly throws open to `90°`.
* Intruders are ignored (PIR disabled), alarm lines stay dead quiet, and security lights remain off.

#### `NIGHT_MODE`
* The gate locks down at `0°` and denies entry via sonar. 
* **Intruder Alert:** If the PIR sensor trips, a high-priority alarm daemon fires: the LED and a 1kHz buzzer strobe out 10 rapid flash cycles before auto-resetting.
* **Manual Override:** Pressing the physical button instantly kills any active alarms, drops a steady illumination line, and swings the gate open for a strict 10-second countdown before locking down again.

---

### `/var/log/the_code_guts`

*"Most programmers copy code, true hackers optimize the timing registers."*

Instead of putting the micro-controller to sleep using standard delay routines, this firmware relies heavily on tracking interval differentials. By comparing current `millis()` counters against stored memory timestamps (`prevSonarTime`, `prevOledTime`, etc.), the hardware polls inputs and updates the glass display at distinct refresh rates without bottlenecking execution.

---

### 📁 Project Documentation

You can access the full academic reports and technical documentation here:
* **[English Version](docs/%5BENGLISH%5D%20Ra%C3%BAl%20Salas%20-%20Home%20Automation%20System.pdf)** (Full system breakdown and specs)
* **[Versió en Català](docs/%5BCATAL%C3%80%5D%20Ra%C3%BAl%20Salas%20-%20Sistema%20Dom%C3%B2tic.pdf)** (Memòria original del projecte de robòtica)

The interactive wiring configuration can be cross-referenced below:

![System Schematic](docs/schematic.png)

---

*"In a world full of closed doors, be the script that automates them."*