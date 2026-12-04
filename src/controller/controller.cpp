

#include "Arduino.h"

#include "controller/controller.h"

#include "_certificates/ca_cert.h"
#include "device_id/device_id.h"
#include "events/events.h"
#include "json/json.h"
#include "router/router.h"
#include "metrics/metrics.h"
#include "monitor/monitor.h"
#include "mqtt/mqtt.h"
#include "ota/ota.h"
#include "provisioner/provisioner.h"
#include "settings/settings.h"
#include "wifi_tools/wifi_tools.h"



#ifndef CA_CERT
    #define CA_CERT OHIOIOT_CA_CERT
#endif


#ifndef MQTT_HOST
    #define MQTT_HOST "mqtt.ohioiot.com"
#endif


#ifndef MQTT_PORT
    #define MQTT_PORT 8883
#endif


char wifi_ssid[WIFI_SSID_LEN];	// defined in wifi_tools.h
char wifi_pass[WIFI_PASS_LEN];


Controller::Controller() {}

Controller controller;


static const char * std_subscription_list[] = {
	"~/~/settings/+",
	"~/~/command/+",
	"~/~/ota/+",
	"~/~/ota_abort",
	"~/~/ota_accept",
	"~/~/ota_rollback",
	"~/~/clear_counters",
	"~/~/restart",
	nullptr
};


static void _publish_one_setting(const char * key, const char * value) {
	char buffer[128] = "";
	json.one_key(buffer, key, value);
	mqtt.publish("~/~/settings", buffer);
}


void Controller::setup(const char * mqtt_user, const char * mqtt_pass) {
    if (!provisioner.creds_already_exist(wifi_ssid, wifi_pass)) {
		provisioner.run_provisioner(wifi_ssid, wifi_pass);
		provisioner.store_creds(wifi_ssid, wifi_pass);
	}
	setup(wifi_ssid, wifi_pass, mqtt_user, mqtt_pass);
}



void Controller::setup(const char * wifi_ssid, const char * wifi_pass, const char * mqtt_user, const char * mqtt_pass) {

    char deviceID[DEVICE_ID_LEN];
    device_id.get_or_set(deviceID);

	wifi_tools.begin(wifi_ssid, wifi_pass);

	mqtt.setup(MQTT_HOST, MQTT_PORT, mqtt_user, mqtt_pass, deviceID, CA_CERT); 

	ota.set_ca_cert(CA_CERT);   // controller owns the cert; inject same root CA into OTA
	ota.initialize();           // start the post-boot rollback clock (see ota.cpp)

	monitor.setup(8000);

	if (strcmp(metrics.reset_reason, "BROWNOUT") == 0) {
		events.increment("wifi_brown_outs");
	}

	mqtt.set_std_subscriptions(std_subscription_list);

	router.set_clear_counter_handler([](const char* code) {
		events.reset_all();   // wipes everything including starts and brown_outs
		monitor.refresh_counters();
	});

	router.set_restart_handler([](const char* code) {
		Serial.println("\n\t### RESTARTING ###\n");
		events.flush();
		WiFi.disconnect();
		delay(100);
		ESP.restart();
	});

	router.set_ota_handler([](const char* group_name, const char* auth_key) {
		ota.update_firmware(group_name, auth_key);
	});

	router.set_ota_abort_handler([]() {
		ota.abort();
	});

	router.set_ota_accept_handler([]() {
		ota.mark_firmware_as_valid();
		mqtt.publish("~/~/response/ota/accepted", ota.get_ota_group());
	});

	router.set_ota_rollback_handler([]() {
		ota.rollback_and_reboot();
	});

	router.set_settings_handler([](const char* key, const char* value) {

		settings.set(key, value);

		if (settings.has(key)) {
			int index = -1;
			for (int i = 0; i < settings.count(); i++) {
				if (strcmp(settings.key_at(i), key) == 0) { index = i; break; }
			}
			if (index >= 0) _publish_one_setting(key, settings.value_at(index));
		}

		return true;
	});
	// 
	// settings.set_failure_handler([](const char* text) {
	// 	static unsigned long last_report = 0;
	// 	if (millis() - last_report < 3000) return;
	// 	last_report = millis();
	// 	mqtt.publish("~/~/messages/post", text);
	// });

	mqtt.set_std_callback(router.main_handler);

}


static bool namespaces_sent = false;

void Controller::loop() {

	if (wifi_tools.is_connected) {

		mqtt.maintain();

		if (mqtt.is_connected) {

			monitor.send_heartbeat();

			_report_boot_ota_outcome();

			_publish_settings_snapshot();

			if (!namespaces_sent) {
				mqtt.publish_namespaces();
				namespaces_sent = true;
			}

		}

	} else {
		
		wifi_tools.reconnect();
		if (wifi_tools.reconnect_attempted) events.increment_ram("wifi_retries");
		mqtt.report_disconnect();

	}

	static bool wifi_was_connected = false;
	static bool mqtt_was_connected = false;
	static bool mqtt_has_connected = false;

	if (wifi_was_connected && !wifi_tools.is_connected) {
		Serial.println("\n\twifi disconnected...\n");
		events.increment_ram("wifi_drops");
	}

	if (!wifi_was_connected && wifi_tools.is_connected) {
		events.flush();
	}

	if (mqtt_was_connected && !mqtt.is_connected) {
		events.increment("mqtt_drops");
	}

	if (!mqtt_was_connected && mqtt.is_connected) {
		if (mqtt_has_connected) events.increment("mqtt_reconnects");
		mqtt_has_connected = true;
	}
	
	wifi_was_connected = wifi_tools.is_connected;
	mqtt_was_connected = mqtt.is_connected;

	ota.check();

	_handle_ota_reporting();

	ota.rollback_if_not_verified_within_time();
	if (provisioner.pin_is_pulled()) {
		Serial.println("\t.. provisioning pin is pulled");
		mqtt.report_disconnect();
		provisioner.run_provisioner(wifi_ssid, wifi_pass);
		provisioner.store_creds(wifi_ssid, wifi_pass);
		wifi_tools.begin(wifi_ssid, wifi_pass);
	}

}


void Controller::_publish_settings_snapshot() {

	if (_settings_snapshot_sent) return;

	if (settings.count() == 0) {
		// Serial.println("\t.. no settings table registered — settings features idle\n");
		_settings_snapshot_sent = true;
		return;
	}

	Serial.println("\t.. publishing settings snapshot");

	for (int i = 0; i < settings.count(); i++) {
		if (settings.key_at(i)[0] == '\0') continue;	// disabled row (bad key / duplicate)
		_publish_one_setting(settings.key_at(i), settings.value_at(i));
	}

	_settings_snapshot_sent = true;
}
