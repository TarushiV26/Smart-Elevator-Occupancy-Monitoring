# Smart Elevator Occupancy Monitoring System Using STM32

## Overview

A microcontroller-based elevator occupancy monitoring prototype developed using the STM32F103C8T6 Blue Pill board. The system estimates passenger occupancy using two IR sensors and measures applied load using a strain-gauge load cell interfaced through the HX711 24-bit ADC module.

The processed information is displayed on an OLED display, while LEDs and a buzzer provide visual and audible alerts based on predefined occupancy and load thresholds.

## Hardware Components

- STM32F103C8T6 (ARM Cortex-M3)
- Two IR obstacle detection sensors
- Strain-gauge load cell (CZL-601)
- HX711 24-bit ADC module
- 1.3-inch 128×64 OLED display
- Green, Yellow and Red LEDs
- Buzzer

## Pin Configuration

| Component | STM32 Pin |
|---|---|
| IR Sensor 1 | PA0 |
| IR Sensor 2 | PA1 |
| HX711 DOUT | PB0 |
| HX711 SCK | PB1 |
| OLED SCL | PB6 |
| OLED SDA | PB7 |
| Green LED | PA8 |
| Yellow LED | PB12 |
| Red LED | PB13 |
| Buzzer | PB14 |

## Working Principle

### 1. Passenger Detection
Two IR sensors detect passenger movement based on their activation sequence.

- IR1 followed by IR2: Entry, occupancy increases.
- IR2 followed by IR1: Exit, occupancy decreases.

A sequence-based algorithm with a timeout mechanism validates detection events.

### 2. Load Measurement
The load cell generates an electrical signal proportional to the applied load. The HX711 amplifies and converts this signal into digital data, which is read by the STM32.

The raw reading is converted into estimated weight using an empty-load offset and calibration factor.

### 3. Status Monitoring
The STM32 evaluates occupancy count, estimated weight and sensor validity to determine the system status.

| Condition | Indication |
|---|---|
| Normal | Green LED |
| Near Full | Yellow LED |
| Lift Full | Red LED and buzzer |
| Overload | Red LED and buzzer |
| Sensor Error | OLED error indication |

### 4. OLED Display
The OLED communicates with the STM32 using the I²C protocol and displays passenger count, estimated weight and current capacity status.

## Software and Tools

- Embedded C
- STM32CubeIDE
- STM32 HAL Libraries
- GPIO Interfacing
- I²C Communication
- HX711 Data Acquisition

## Key Concepts Demonstrated

- STM32 microcontroller programming
- Embedded firmware development
- Sensor interfacing and data acquisition
- State-based directional detection
- Load-cell calibration
- Threshold-based decision logic
- Hardware-software integration

## Future Scope

- Wireless monitoring using Wi-Fi or Bluetooth
- Improved multi-person detection
- Advanced sensor calibration and filtering
- Data logging and analysis
- Centralized monitoring of multiple elevators
- Evaluation for real-elevator integration with appropriate safety validation

## Limitations

This is an educational monitoring prototype. It is not certified for installation in real elevators and does not control elevator movement or replace certified elevator safety systems. Load measurements are approximate and depend on mechanical mounting and calibration.

## Author

[Your Name]

## License

This project is available under the MIT License.
