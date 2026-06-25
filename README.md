# Aircraft Fuel Transfer System (Crossfeed Control) ✈️

This project simulates a commercial aircraft's fuel transfer system designed to maintain lateral center of gravity stability. Developed for the *Electronic System Design And Programming* course.

## 🛠️ Technologies & Hardware Simulated
* **Microcontroller:** ATmega328P
* **Programming:** Bare-Metal C (Direct register manipulation)
* **Simulation Environment:** Proteus Design Suite
* **Components:** TL082 (Op-Amps as Voltage Followers), CD4094 (Shift Registers), Servomotor (PWM controlled), 7-Segment Displays.

## ⚙️ Key Features
* Custom Software PWM generation using Timer 1 (avoiding latency and library dependencies).
* Signal conditioning using buffers to prevent ADC voltage drops.
* Multiplexing for real-time EICAS telemetry visualization.
* Proportional servomotor control based on fuel mass difference ($>200kg$ deadband).

## 👥 Authors
* Ruben Alonso Cortés
* Mario de la Fuente Martorell
* Pablo Blázquez Durbá
