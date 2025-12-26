# Ultrasonic Sensor Based Touchless Piano 🎹

This project is an advanced touchless mini piano system developed using **Arduino Uno** and an **HC-SR04 ultrasonic distance sensor**.  
Hand distance is measured in real time, filtered for stability, and mapped to musical notes, system modes, and visual feedback components.

The project goes beyond a basic sensor experiment by integrating **state-based control, analog parameter tuning, visual feedback, and real-time monitoring**.

---

## Features
- 🎶 **Distance-based piano notes** (Do–Re–Mi–Fa–Sol–La–Si–Do)
- 🎼 **Dual-octave piano system** (low and high octave switching)
- 🎵 **Dedicated song mode** triggered at a specific distance range
- 🔘 **Manual mode control** via button (AUTO / PIANO / SONG)
- 🎚 **Analog parameter tuning** using joystick (sensor filtering & sensitivity)
- 🖥 **Real-time system monitoring** with 16x2 I2C LCD
- 💡 **Visual feedback** using LEDs for modes and octaves
- 🔊 Passive buzzer sound output
- 🧪 Fully simulated using **Wokwi**

---

## System Modes (Finite State Machine)
The system is designed using a **Finite State Machine (FSM)** approach:

- **AUTO MODE**
  - Sensor automatically selects behavior based on distance
- **PIANO MODE**
  - Only piano functionality is active
- **SONG MODE**
  - Only song playback is active

Modes can be switched manually using a push button.

---

## Distance Mapping
| Distance Range | Behavior |
|---------------|----------|
| 5–45 cm | Piano mode (Low octave) |
| 46–90 cm | Piano mode (High octave) |
| 160–170 cm | Song mode (Üsküdar’a Gider İken) |
| Other ranges | Idle / Silent |

---

## Noise Filtering & Parameter Tuning
- Ultrasonic sensor measurements are filtered using an  
  **Exponential Moving Average (EMA)** algorithm to reduce noise.
- Filter strength and sensitivity are adjusted in real time using an **analog joystick**.

This prevents unstable note switching and improves user experience.

---

## Hardware Components
- Arduino Uno
- HC-SR04 Ultrasonic Distance Sensor
- Passive Buzzer
- 16x2 I2C LCD Display
- Push Button (Mode selection)
- Analog Joystick (Parameter tuning)
- 4 LEDs with current-limiting resistors

---

## Technologies
- **Arduino (C / C++)**
- Embedded Systems Programming
- Finite State Machines (FSM)
- Ultrasonic Sensing
- I2C Communication
- Analog Signal Processing
- Wokwi Arduino Simulator

---

## Simulation
The entire system is designed and tested in a virtual environment using **Wokwi**, allowing full interaction with sensors, controls, and outputs.

---

## Author
**Selanur Ayaz**  
Software Engineering Student  
