#include <OhioIoT-Champion.h>


#define WIFI_SSID  "your-wifi-name"
#define WIFI_PASS  "your-wifi-password"
#define MQTT_USER  "your-mqtt-username"      // found in the Settings tab of the OhioIoT app
#define MQTT_PASS  "your-mqtt-password"      // found in the Settings tab of the OhioIoT app

void setup() {

	Serial.begin(115200);
	Serial.println("\n\n\n+++++++++++  DEVICE BOOT  ++++++++++++++++++++++++++++++++++\n");

	controller.setup(MQTT_USER, MQTT_PASS);  // launches the provisioner if no wifi credentials are stored

}

void loop() {

	controller.loop();

}
