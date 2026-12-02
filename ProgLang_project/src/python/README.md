# Python UI and ESP32 Wi-Fi

In `include/wifi_credentials.h`, replace the Wi-Fi verification strings with your own 2.4Ghz Wi-Fi. I don't think esp32's
support 5Ghz Wi-Fi. 

run `python src/python/main.py`
In the application, enter the ip address given by the serial monitor on the terminal. 
Press connect, then your UI environment should be setup. 

The firmware is currently configured for 30 NeoPixels.

Connect the NeoPixel data input to GPIO 18 of the esp32. 
Power the LED strip from an appropriate external supply(in my case 5v) and connect its ground to ESP32 ground.
