# OhioIoT — Champion SDK for Arduino IDE

[(back to OhioIoT Firmware)](https://github.com/OhioIoT-Firmware)

The **Champion** tier of the OhioIoT firmware SDK for ESP32.

Connecting is simple: add the library, enter your WiFi and OhioIoT credentials, and upload.  There is no device registration.  The SDK keeps WiFi connected (it retries every 10 seconds) and keeps MQTT connected (it retries every 5 seconds).

Requirements: ESP32 core 3.3.12 and PubSubClient 2.8 or later.

The SDK connects to `mqtt.ohioiot.com` on port **8883** with TLS.  The CA certificate is built into the SDK, so you don't download a cert or create a `ca_cert.h` file.

## Install

1. In Arduino IDE, add ESP32 board support if you do not already have it: **File -> Preferences**, set Additional Board Manager URLs to `https://espressif.github.io/arduino-esp32/package_esp32_index.json`, then **Tools -> Board -> Boards Manager**, install **esp32** by Espressif Systems, version **3.3.12**.
2. **Tools -> Manage Libraries**, install **PubSubClient** by Nick O'Leary (2.8 or later).
3. On GitHub, use the green **Code** button -> Download ZIP.  (The unzipped folder is named like `Champion-ArduinoIDE-main`.  That is expected.)
4. Arduino IDE: **Sketch -> Include Library -> Add .ZIP Library**, and choose that ZIP.  If the IDE rejects the folder name, copy the unzipped folder into `Documents/Arduino/libraries/` (you can rename it to OhioIoT-Champion) and restart the IDE.
5. Open **File -> Examples -> OhioIoT-Champion -> Basic**.  Do not start from a blank sketch.

## Connect to the broker

1. Enter your WiFi name and password in the `#define` lines at the top of the sketch (the `.ino` file).  The values go right in the sketch, not in a separate file.
2. Enter the MQTT username and password from the OhioIoT app's settings page, in those same `#define` lines at the top of the sketch.

<!-- todo: settings page screenshot -->

3. Optional, for a local broker only: create a `build_opt.h` file in the same folder as the `.ino`, with these compiler flags (a `#define` in the sketch will not work, because the MQTT code is compiled separately):

```
-DALLOW_INSECURE_MQTT
-DMQTT_HOST=\"192.168.x.x\"
-DMQTT_PORT=1883
```

Do a clean rebuild after you add or change this file.  In this mode there is no TLS, and the username and password are not sent to the broker.  The username is still used to build `~/` topics.  Port 1883 will not work with the OhioIoT broker.

4. Upload.  Open the Serial Monitor at 115200 baud and wait for `mqtt connected`.

For everything else about the SDK, see the [docs](https://ohioiot.com/docs/code-samples/install-the-champion).

This code is still in development.  Questions or feedback: [ohioiot.com/contact](https://ohioiot.com/contact).

*[OhioIoT](https://ohioiot.com) is an IoT platform.  Built around ESP32.  Works with Raspberry Pi or any MQTT device.*
