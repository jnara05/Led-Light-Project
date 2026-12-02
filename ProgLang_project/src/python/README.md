# Python UI and ESP32 Wi-Fi

In `include/wifi_credentials.h`, replace `YOUR_WIFI_NAME` and
`YOUR_WIFI_PASSWORD` with your router's 2.4 GHz Wi-Fi credentials. Upload the
firmware. The ESP32's IP address is printed in the PlatformIO Serial Monitor
at 115200 baud and shown on the OLED. Keep the computer and ESP32 on the same
Wi-Fi network.

Open `http://<ESP32-IP>/` in a browser to change speed, brightness, and color.
Alternatively, run `python src/python/main.py`, enter the IP address in the
Wi-Fi control, and click **Connect**. If the connection times out, check the
credentials and confirm that the router allows devices on the network to
communicate with one another (guest Wi-Fi may block this).

The firmware is configured for 30 NeoPixels. Its browser controls use the
`/set` endpoint with `speed`, `brightness`, and `color` form values.

Connect the NeoPixel data input to GPIO 18 and the SSD1306 OLED to the ESP32
I2C pins (SDA 21, SCL 22). Power the LED strip from an appropriate external
supply and connect its ground to ESP32 ground.
