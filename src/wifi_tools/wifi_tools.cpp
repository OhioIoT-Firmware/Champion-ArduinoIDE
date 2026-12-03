

#include "wifi_tools/wifi_tools.h"
#include "Arduino.h"

WiFi_Tools::WiFi_Tools() {}

WiFi_Tools wifi_tools;

void WiFi_Tools::begin(const char * ssid, const char * pass) {
	// turn auto-reconnect off  core 3 would retry in a tight loop
	WiFi.setAutoReconnect(false);
	WiFi.persistent(false);
	WiFi.onEvent(_event_handler);

	strlcpy(_ssid, ssid, WIFI_SSID_LEN);
	strlcpy(_pass, pass, WIFI_PASS_LEN);
	_should_reconnect = false;

	Serial.println("\n\twifi connecting...");
	WiFi.begin(_ssid, _pass);
}

bool WiFi_Tools::reconnect() {

	reconnect_attempted = false;

	if (!_should_reconnect) return false;
    if (millis() - _reconnect_timer < RECONNECT_INTERVAL) return false;

	Serial.println("\n\treconnecting...\n");

	// wifi.reconnect is not the same on every core  disconnect then begin starts a fresh join on both  the core retries the first disconnect after boot  the 10ms pause lets the cancel finish
	_should_reconnect = false;
	WiFi.disconnect(false);
	delay(10);
	_should_reconnect = false;   // the cancel's own disconnect event can re-arm this

	WiFi.begin(_ssid, _pass);

	reconnect_attempted = true;
	return true;
}

void WiFi_Tools::_event_handler(WiFiEvent_t event, WiFiEventInfo_t info) {

	if (wifi_tools._event_logging_enabled) wifi_tools._log_event(event, info);	
	
	if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
		// keep this handler tiny  the wifi event task is not the place for nvs writes
		wifi_tools.is_connected = false;

		// assoc_leave means we disconnected on purpose
		if (info.wifi_sta_disconnected.reason == WIFI_REASON_ASSOC_LEAVE) {
			wifi_tools._should_reconnect = false;
			return;
		}

		// the core retries the first disconnect after boot once  let that finish then arm the timer in reconnect
		if (wifi_tools._first_disconnect) {
			wifi_tools._first_disconnect = false;
			return;
		}

		if (!wifi_tools._should_reconnect) {
			wifi_tools._reconnect_timer = millis();
			wifi_tools._should_reconnect = true;
		}
	}

	if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
		if (!wifi_tools.is_connected) Serial.println("\twifi connected...\n");
		wifi_tools.is_connected = true;
		wifi_tools._should_reconnect = false;
	}

}


void WiFi_Tools::log_events() {
	_event_logging_enabled = true;
}
