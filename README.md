LightSpeed is a laser communication project using two ESP32 boards. I built the transmitter and receiver circuits and made C++ and Python versions of Pong to use with them.

To run the Python game, open a terminal in the game folder. Install the packages with py -m pip install pygame-ce pyserial, then run py game.py.

For two laptops, upload the firmware to both boards using PlatformIO, align the lasers with the opposite receivers and close any serial monitors. Run py game.py B COM5 1000 on B first, then py game.py A COM6 1000 on A. Replace the COM ports with your own. Both players use W/S.

Demo video coming soon
