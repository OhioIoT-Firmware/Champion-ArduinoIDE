

#include "monitor/monitor.h"
#include "Arduino.h"
#include "mqtt/mqtt.h"

#include "json/json.h"
#include "events/events.h"
#include "metrics/metrics.h"


Monitor::Monitor() {}

Monitor monitor;

void Monitor::setup(int interval) {
	events.load_all();
	events.increment("starts");
	metrics.check_all();
	_interval = interval;
}


// if the boot packet never went out ship it on the first successful tick
void Monitor::send_heartbeat() {

	// rewind the timer on mqtt connect so the first heartbeat fires immediately
	if (mqtt.is_connected && !_mqtt_was_connected) {
		_heartbeat_timer = millis() - _interval;
		_heartbeat_counter = 0;
	}
	_mqtt_was_connected = mqtt.is_connected;

	if (millis() - _heartbeat_timer > _interval) {

		if (_heartbeat_counter == 0) {

			metrics.check_all();
			send_identity();
			send_firmware();
			send_session();
			send_network();
			send_counters();
			send_runtime();


		} else {

			metrics.check_dynamic();
			if (_heartbeat_counter % 2) {
				send_counters();
			} else {
				send_runtime();
			}
			
		}

		_heartbeat_counter++;
		if (_heartbeat_counter > STATIC_REFRESH_EVERY) _heartbeat_counter = 0; 

		_heartbeat_timer = millis();
	}

}


void Monitor::refresh_counters() {
	send_session();
	send_counters();
}


void Monitor::send_identity() {

	char buffer[160] = "";

	json.first_key(buffer, "chip_mdl",  metrics.chip_model);
	json.add_key(buffer,   "chip_rev",  metrics.chip_revision);
	json.add_key(buffer,   "cores",     metrics.chip_cores);
	json.add_key(buffer,   "cpu_freq",  metrics.cpu_freq);
	json.last_key(buffer,  "flsh_size", metrics.flash_chip_size);

	mqtt.publish("~/~/status", buffer);
}


void Monitor::send_firmware() {

	char buffer[128] = "";

	json.first_key(buffer, "fw_hash",    metrics.fw_hash);
	json.last_key(buffer,  "fw_bld_date", metrics.fw_built);

	mqtt.publish("~/~/status", buffer);
}


// brownouts are only detected at boot via the reset reason
void Monitor::send_session() {

	char buffer[126] = "";
	char number_holder[12];

	itoa(events.starts, number_holder, 10);
	json.first_key(buffer, "starts", number_holder);

	json.add_key(buffer, "reset_reason", metrics.reset_reason);

	itoa(events.wifi_brown_outs, number_holder, 10);
	json.last_key(buffer,  "wifi_brown_outs", number_holder);

	mqtt.publish("~/~/status", buffer);
}


void Monitor::send_network() {

	char buffer[160] = "";

	json.first_key(buffer,   "SSID",        metrics.SSID);
	json.add_key(buffer, "local_IP",    metrics.local_IP);
	json.last_key(buffer,  "mac_address", metrics.mac_address);

	mqtt.publish("~/~/status", buffer);
}


// rssi also rides on the counters heartbeat so it lands every tick not every other
void Monitor::send_counters() {

	char buffer[126] = "";
	char number_holder[8];

	itoa(events.wifi_retries, number_holder, 10);
	json.first_key(buffer, "wifi_retries", number_holder);
	itoa(events.wifi_drops,   number_holder, 10);
	json.add_key(buffer,   "wifi_drops",   number_holder);
	itoa(events.mqtt_reconnects, number_holder, 10);
	json.add_key(buffer,   "mqtt_reconnects", number_holder);
	itoa(events.mqtt_drops,   number_holder, 10);
	json.add_key(buffer,   "mqtt_drops",   number_holder);
	json.last_key(buffer,  "spot_rssi",    metrics.spot_rssi);

	mqtt.publish("~/~/status", buffer);
}


void Monitor::send_runtime() {

	char buffer[126] = "";

	json.first_key(buffer, "free_heap_kb",     metrics.free_heap_kb);
	json.add_key(buffer,   "min_free_heap_kb", metrics.min_free_heap_kb);
	json.add_key(buffer,   "spot_rssi",     metrics.spot_rssi);
	json.last_key(buffer,  "uptime",      metrics.uptime_s);

	mqtt.publish("~/~/status", buffer);
}
