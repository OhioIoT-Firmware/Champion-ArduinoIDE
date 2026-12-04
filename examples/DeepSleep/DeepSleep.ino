#include <OhioIoT-Champion.h>


#define WIFI_SSID  "your-wifi-name"
#define WIFI_PASS  "your-wifi-password"
#define MQTT_USER  "your-mqtt-username"      // found in the Settings tab of the OhioIoT app
#define MQTT_PASS  "your-mqtt-password"      // found in the Settings tab of the OhioIoT app

void setup() {

	Serial.begin(115200);
	Serial.println("\n\n\n+++++++++++  DEVICE BOOT  ++++++++++++++++++++++++++++++++++\n");

	controller.setup(WIFI_SSID, WIFI_PASS, MQTT_USER, MQTT_PASS);

}

void loop() {

	controller.loop();

	if (mqtt.is_connected) {


		// this is just a test topic and doesn't feed a graph
		mqtt.publish("~/~/test", "hello");

		power.sleep(30);


	}

}
