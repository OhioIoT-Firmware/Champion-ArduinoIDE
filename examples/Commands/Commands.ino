#include <OhioIoT-Champion.h>


#define WIFI_SSID  "your-wifi-name"
#define WIFI_PASS  "your-wifi-password"
#define MQTT_USER  "your-mqtt-username"      // found in the Settings tab of the OhioIoT app
#define MQTT_PASS  "your-mqtt-password"      // found in the Settings tab of the OhioIoT app



static const char * command_namespaces[] = {
	"pump",
	"lights",
	nullptr
};


// return true if the command is yours; leave error empty on success or write a reason into it on failure
// return false if the command is not yours
bool commandHandler(const char * command, const char * payload, char * error) {
	Serial.println(payload);
	return true;
}

void setup() {

	Serial.begin(115200);
	Serial.println("\n\n\n+++++++++++  DEVICE BOOT  ++++++++++++++++++++++++++++++++++\n");

	controller.setup(WIFI_SSID, WIFI_PASS, MQTT_USER, MQTT_PASS);


	mqtt.set_command_namespaces(command_namespaces);
	router.set_command_handler(commandHandler);


}

void loop() {

	controller.loop();

}
