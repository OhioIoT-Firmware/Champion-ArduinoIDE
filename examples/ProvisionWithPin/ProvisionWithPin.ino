#include <OhioIoT-Champion.h>


#define WIFI_SSID  "your-wifi-name"
#define WIFI_PASS  "your-wifi-password"
#define MQTT_USER  "your-mqtt-username"      // found in the Settings tab of the OhioIoT app
#define MQTT_PASS  "your-mqtt-password"      // found in the Settings tab of the OhioIoT app

void setup() {

	Serial.begin(115200);
	Serial.println("\n\n\n+++++++++++  DEVICE BOOT  ++++++++++++++++++++++++++++++++++\n");

	controller.setup(WIFI_SSID, WIFI_PASS, MQTT_USER, MQTT_PASS);


	provisioner.set_pin(15);  // hold pin 15 low for three seconds to open the portal


}

void loop() {

	controller.loop();

}
