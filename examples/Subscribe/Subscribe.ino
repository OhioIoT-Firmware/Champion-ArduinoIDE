#include <OhioIoT-Champion.h>


#define WIFI_SSID  "your-wifi-name"
#define WIFI_PASS  "your-wifi-password"
#define MQTT_USER  ""      // found in the Settings tab of the OhioIoT app
#define MQTT_PASS  ""  // found in the Settings tab of the OhioIoT app



static const char * subscription_list[] = {
	"~/~/inbox",
	nullptr
};

// runs for every message that arrives on a topic above
void messageHandler(char * topic, char * payload) {
	Serial.println(payload);
}



void setup() {

	Serial.begin(115200);
	Serial.println("\n\n\n+++++++++++  DEVICE BOOT  ++++++++++++++++++++++++++++++++++\n");

	controller.setup(WIFI_SSID, WIFI_PASS, MQTT_USER, MQTT_PASS);


	mqtt.set_subscriptions(subscription_list);
	mqtt.set_callback(messageHandler);




}

void loop() {

	controller.loop();

}
