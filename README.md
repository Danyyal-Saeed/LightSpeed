# LightSpeed

LightSpeed uses two ESP32 boards with laser transmitters and receivers to exchange Pong game data. It includes C++ and Python games, packet error checking, and a test mode that saves link measurements to CSV.

[Demo video on my portfolio](https://danyyalsportfollio.netlify.app)

## Files

- src/main.cpp — firmware uploaded to both ESP32s.
- platformio.ini — ESP32 build settings.
- game/game.py — Python game.
- game/Start.cpp — complete C++ game.

## 1. Upload the firmware to both boards

Open the LightSpeed project folder in VS Code. Open the folder containing platformio.ini, not just the src or game folder.

Use the existing circuits:
- GPIO17 controls the laser through the transistor.
- GPIO34 reads the receiver through the resistor voltage divider.
- Each board needs USB power.

Close any games and serial monitors. To stop a serial monitor, click its terminal and press Ctrl+C.

Plug in only the first ESP32. Open Terminal → New Terminal in VS Code.

Run this to find its COM port:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" device list
```

The examples below use COM6 for A and COM5 for B. Replace these with your actual ports.

Upload to the first board:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e esp32dev -t upload --upload-port COM6
```

Wait for SUCCESS.

Unplug the first board and connect the second. Run the device list command again to find its port.

Upload the same firmware to the second board:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e esp32dev -t upload --upload-port COM5
```

Wait for SUCCESS.

The firmware stays on the boards after unplugging them. You only need to upload again when changing the firmware.

The lasers stay off until the computer starts a game or test session.

## 2. Prepare Python

On each laptop that will run the game, open a terminal in the LightSpeed project folder.

Install the packages:

```powershell
py -m pip install pygame-ce pyserial
```

Enter the game folder:

```powershell
cd game
```

Run all the remaining game commands from this folder.

## 3. Test the game locally

```powershell
py game.py
```

Click inside the game window.

W/S moves the left paddle. The arrow keys move the right paddle. R resets the game. First to nine wins.

Close this window before starting the laser version.

## 4. Play through the lasers

Power both boards at the same time. Aim A's laser at B's receiver and B's laser at A's receiver.

You can connect one board to each laptop, or test both boards on one computer using two separate terminals.

Close all serial monitors.

To check the ports on the computer currently running the game:

```powershell
py -m serial.tools.list_ports
```

COM numbers can change when moving a board to another laptop.

Start B first and leave it running:

```powershell
py game.py B COM5 1000
```

Then start A in the other laptop or terminal:

```powershell
py game.py A COM6 1000
```

Both players use W/S. A controls the left paddle and calculates the ball position and score. B controls the right paddle. R on A resets the game.

The game configures the boards automatically. A working connection shows LINK OK.

1000 is the optical bit rate. Both sides must use the same rate.

## 5. Run the C++ version

These commands assume MSYS2 is installed at C:\msys64.

From the game folder:

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
g++ -std=c++17 -O2 -static -pthread Start.cpp -o Pong.exe -luser32 -lgdi32 -lopengl32
.\Pong.exe
```

Compile Start.cpp only. It contains the complete C++ application.

For the laser link, start B first:

```powershell
.\Pong.exe B COM5 1000
```

Then start A:

```powershell
.\Pong.exe A COM6 1000
```

You can also use Python on one laptop and C++ on the other.

## 6. Measure the laser link

Close the games first. Keep both boards powered and both laser directions aligned.

On B:

```powershell
py game.py B COM5 1000 test
```

On A:

```powershell
py game.py A COM6 1000 test 60
```

A runs for 60 seconds and saves results_python.csv in its terminal's current folder.

Stop B with Ctrl+C after A finishes.

The CSV records successful round trips, failed transactions, optical round-trip latency, and confirmed forward payload throughput.

For C++ tests, replace py game.py with .\Pong.exe. The C++ application saves results.csv.

Supported bit rates are 100, 250, 500, 1000, and 2000. If nothing returns at 1000, try 100 on both sides and work upward.

## Troubleshooting

If the COM port cannot open, close any serial monitor or other game using it. Check the port number again.

If you get "No firmware reply", check that the current src/main.cpp was uploaded successfully to that board.

If you get "WAITING FOR LINK" or returned=0, check both boards are running, both laser directions are aligned, and both commands use the same bit rate.
