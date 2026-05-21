# IoT-Based Environmental Monitoring System with ESP32, MQTT and Node-RED

This project is an IoT-based temperature and air quality monitoring system developed using ESP32, Wokwi, MQTT, PlatformIO, and Node-RED. The system is designed to measure environmental values such as temperature, humidity, heat index, and air quality in a simulated hardware environment. The collected data is transmitted to a Node-RED dashboard through MQTT, where users can monitor live sensor values, view charts, check system status, and send control commands to the device.

The project was developed and tested in the Wokwi simulation environment instead of using physical hardware. This provided flexibility during development and made it easier to test different sensors, output components, and communication features.

---

## Project Overview

The main purpose of this project is to create a real-time environmental monitoring system using common IoT technologies. The simulated ESP32 reads sensor data, processes the values, determines the current environmental status, and sends the results to a dashboard.

The system supports both monitoring and control features. While the ESP32 publishes sensor data to MQTT topics, the Node-RED dashboard can also send commands back to the ESP32. This makes the project interactive instead of being only a passive monitoring system.

---

## Features

- Real-time temperature monitoring
- Humidity measurement
- Heat index calculation
- Air quality monitoring
- OLED display for local visualization
- LED and buzzer warning outputs
- MQTT-based data transmission
- Node-RED dashboard interface
- Live gauges and historical charts
- Average value statistics
- Remote command support from dashboard
- Simulated hardware testing with Wokwi

---

## Technologies Used

### ESP32

ESP32 is used as the main microcontroller of the project. It reads sensor values, processes environmental data, controls output components, and communicates with the MQTT broker over Wi-Fi.

### Wokwi

Wokwi is used as the hardware simulation environment. The ESP32, sensors, OLED display, LED, and buzzer are all created and tested virtually in Wokwi. This allows the system to be developed without physical hardware.

### PlatformIO

PlatformIO is used inside VS Code to develop and manage the ESP32 code. It handles project structure, libraries, compilation, and board configuration in a more organized way than a basic Arduino IDE workflow.

### MQTT

MQTT is used as the communication protocol between the ESP32 and Node-RED. The ESP32 publishes sensor data and system status, while Node-RED sends control commands back to the device.

### Node-RED

Node-RED is used to create the dashboard and control interface. It receives MQTT messages, visualizes the data with gauges and charts, displays statistics, and sends commands to the ESP32.

---

## Hardware Components

The simulated circuit includes the following components:

- ESP32 development board
- DHT22 temperature and humidity sensor
- Analog air quality sensor
- OLED display
- LED
- Buzzer
- Resistor and wiring connections

All components are simulated in Wokwi.

---

## Project File Structure

```text
BBM460_MQTT_TEMP_MONITOR/
│
├── .pio/
│   ├── build/
│   └── libdeps/
│
├── .vscode/
│   ├── c_cpp_properties.json
│   ├── extensions.json
│   └── launch.json
│
├── include/
│   └── README
│
├── lib/
│   └── README
│
├── src/
│   └── main.cpp
│
├── test/
│   └── README
│
├── .gitignore
├── diagram.json
├── platformio.ini
├── readme.txt
├── wokwi.toml
└── flows.json

src/main.cpp

This file contains the main ESP32 program code. Sensor reading, heat index calculation, MQTT connection, MQTT publishing, command handling, OLED display updates, LED control, and buzzer logic are implemented in this file.

diagram.json

This file contains the Wokwi circuit design. It defines the simulated hardware components used in the project and the connections between them. Components such as the ESP32, DHT22 sensor, OLED display, air quality sensor, LED, and buzzer are represented in this file.

platformio.ini

This file is the PlatformIO configuration file. It defines the board type, framework, required libraries, serial settings, and project build configuration. It connects the ESP32 development environment with the required Arduino libraries and PlatformIO settings.

wokwi.toml

This file is used to connect the PlatformIO project with the Wokwi simulation environment. It tells Wokwi which firmware and project files should be used while running the simulation. It is required for running the ESP32 project properly inside Wokwi through VS Code.

flows.json

This file contains the exported Node-RED flow. It includes the dashboard design, MQTT input and output nodes, charts, gauges, text indicators, buttons, sliders, and command logic. This file can be imported into Node-RED to recreate the dashboard interface.

.vscode/

This folder contains VS Code configuration files. These files help with C/C++ settings, extensions, and launch configurations.

.pio/

This folder is automatically generated by PlatformIO. It contains build files and downloaded library dependencies. It should not normally be edited manually.

include/, lib/, and test/

These folders are part of the default PlatformIO project structure. They can be used for header files, custom libraries, and tests if the project is expanded in the future.

MQTT Communication

The system uses MQTT topics to organize communication between ESP32 and Node-RED. The ESP32 publishes sensor data, status information, alert messages, configuration values, and availability information. Node-RED subscribes to these topics and displays the received values on the dashboard.

The dashboard also sends commands to the ESP32 through a command topic. These commands can be used to change system settings such as data publishing interval, warning temperature limit, and critical temperature limit.

General data flow:

Sensors → ESP32 → MQTT Broker → Node-RED Dashboard

General command flow:

Node-RED Dashboard → MQTT Broker → ESP32
Node-RED Dashboard

The Node-RED dashboard provides a visual interface for the project. It includes:

Temperature gauge
Humidity gauge
Heat index gauge
Air quality gauge
Live status indicators
Historical charts
Average statistics
Command controls
Reset buttons

The dashboard makes the system easier to monitor and control in real time.

How to Run the Project
1. Open the Project in VS Code

Open the project folder in Visual Studio Code.

2. Install PlatformIO Extension

Install the PlatformIO extension in VS Code if it is not already installed.

3. Check platformio.ini

Make sure the board, framework, and libraries are correctly defined in the platformio.ini file.

4. Run Wokwi Simulation

Use Wokwi inside VS Code to start the ESP32 simulation. The circuit design is loaded from diagram.json, and the simulation configuration is handled by wokwi.toml.

5. Start Node-RED

Open Node-RED and import the flows.json file.

6. Connect to MQTT Broker

Make sure both ESP32 and Node-RED are connected to the same MQTT broker and use the same topic structure.

7. Open Dashboard

Open the Node-RED dashboard to monitor live sensor values and send commands to the ESP32.

Conclusion

This project demonstrates how an IoT-based environmental monitoring system can be designed, simulated, and controlled using ESP32, Wokwi, MQTT, PlatformIO, and Node-RED. The system can monitor temperature, humidity, heat index, and air quality values in real time. It also supports remote commands through the dashboard, which makes the project interactive and flexible.

Since the project is simulation-based, it can be developed and tested faster than a physical hardware setup. The same structure can also be adapted to a real ESP32-based system in the future.