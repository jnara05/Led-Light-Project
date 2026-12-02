# Python UI and ESP32 Wi-Fi

Copy `include/wifi_credentials.h.example` to
`include/wifi_credentials.h`, then replace `YOUR_WIFI_SSID` and
`YOUR_WIFI_PASSWORD` with your router's 2.4 GHz Wi-Fi credentials.
`wifi_credentials.h` is ignored by Git. Upload the firmware. The ESP32's IP
address is printed in the PlatformIO Serial Monitor at 115200 baud. Keep the
computer and ESP32 on the same Wi-Fi network.

Run `python src/python/main.py`, enter the IP address in the Wi-Fi control,
and click **Connect**. The Tkinter UI sends speed, brightness, and color
changes directly to the ESP32 through HTTP. If the connection times out,
check the credentials and confirm that the router allows devices on the
network to communicate with one another (guest Wi-Fi may block this).

The firmware is configured for 30 NeoPixels. It does not serve HTML or
JavaScript. The Python UI and other HTTP clients use `/settings` and `/set`
with `speed`, `brightness`, and `color` form values.

Connect the NeoPixel data input to GPIO 18. Power the LED strip from an
appropriate external supply and connect its ground to ESP32 ground.
