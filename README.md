# LightSpeed — ESP32 Optical Communication

Built an optical communication prototype using two ESP32 boards, laser transmitters, and photodiode receivers. Developed C++ and Python Pong applications with USB serial interfaces for exchanging game data through the ESP32 nodes.

**Demo video coming soon.**

## Features

- Two laser transmitter and receiver circuits.
- Transistor-controlled laser switching.
- Embedded C++ firmware with packet framing, sequence numbers, and CRC-8 error detection.
- C++ and Python Pong applications.
- Five-byte application payloads containing paddle positions and game state.
- Benchmark mode with CSV measurement logging.

## Hardware

- Two ESP32-WROOM development boards.
- Two laser transmitter modules.
- Two photodiode receiver modules.
- 2N2222A transistors.
- Resistors, breadboards, jumper wires, and USB cables.

## How it works

Each laptop communicates with its ESP32 over USB serial. The ESP32 converts outgoing packets into laser pulses and reads incoming pulses through its receiver.

Player A controls the left paddle and calculates the ball position and score. Player B controls the right paddle and sends its position back. The C++ and Python applications share the same packet format.

## Run the Python game

Open a terminal in the folder containing game.py.

Install dependencies:

```powershell
py -m pip install pygame-ce pyserial
```

Run locally:

```powershell
py game.py
```

Controls: W/S for the left paddle, arrow keys for the right paddle, and R to reset. First to nine wins.

## Run the C++ game

Requires a Windows C++ compiler. With MSYS2 installed at its default location, open PowerShell in the folder containing Start.cpp:

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
g++ -std=c++17 -O2 -static -pthread Start.cpp -o Pong.exe -luser32 -lgdi32 -lopengl32
.\Pong.exe
```

## Two-laptop mode

Upload the project's ESP32 firmware to both boards using PlatformIO. Aim each laser at the opposite board's receiver and close any serial monitors.

Replace the example COM ports below with the actual ports on each laptop.

Start B first:

```powershell
py game.py B COM5 1000
```

Then start A:

```powershell
py game.py A COM6 1000
```

Both players use W/S. Player A can press R to reset.

For the C++ application, use the same arguments after .\Pong.exe instead of py game.py.

## Benchmark mode

On B:

```powershell
py game.py B COM5 1000 test
```

On A:

```powershell
py game.py A COM6 1000 test 60
```

A saves results to results_python.csv after the test. Stop B with Ctrl+C.

Measurements include successful round trips, failed transactions, optical round-trip latency, and confirmed forward payload throughput.

Supported optical bit rates: 100, 250, 500, 1000, and 2000 bits per second. Use the same rate on both boards.

## Testing

- Demonstrated basic optical character reception on hardware.
- Ran the Python Pong application locally.
- Checked game logic, packet compatibility, and CSV logging in software.
