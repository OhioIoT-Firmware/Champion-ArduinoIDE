
/*
	OTA "reporting" is handled in the controller.  It's not required for general OTA operation
*/

#include "Arduino.h"

#include "controller/controller.h"

#include "mqtt/mqtt.h"
#include "ota/ota.h"


#ifndef OTA_PROGRESS_INCREMENT
    #define OTA_PROGRESS_INCREMENT 2
#endif


void Controller::_handle_ota_reporting() {

	static int        last_published_pct = -1;
	static OTA::State last_state         = OTA::IDLE;

	OTA::State state = ota.get_state();

	if (state == OTA::IN_PROGRESS) {
		int pct         = ota.get_percent();
		int bucket      = pct / OTA_PROGRESS_INCREMENT;
		int last_bucket = (last_published_pct < 0)
		                    ? -1
		                    : last_published_pct / OTA_PROGRESS_INCREMENT;
		if (bucket != last_bucket || pct == 100) {
			mqtt.publish("~/~/response/ota/progress", pct);
			last_published_pct = pct;
		}
	}

	if (state != last_state) {

		if (state == OTA::SUCCESS) {
			mqtt.publish("~/~/response/ota/complete", ota.get_ota_group());
			for (int i = 0; i < 5; i++) {
				mqtt.maintain();
				delay(100);
			}
			ESP.restart();
		}
		else if (state == OTA::FAILED) {
			mqtt.publish("~/~/response/ota/failed", "error");
			ota.acknowledge();
			last_published_pct = -1;
		}
		else if (state == OTA::ABORTED) {
			mqtt.publish("~/~/response/ota/aborted", ota.get_abort_reason());
			ota.acknowledge();
			last_published_pct = -1;
		}

		last_state = state;
	}
}


void Controller::_report_boot_ota_outcome() {

	if (_boot_outcome_reported) return;
	_boot_outcome_reported = true;

	if (!ota.ota_was_pending_on_boot()) {
		return;
	}

	char group[64];
	strlcpy(group, ota.get_ota_group(), sizeof(group));

	if (!ota.was_rolled_back()) {
		#ifndef REQUIRE_MANUAL_FIRMWARE_ACCEPT
			Serial.println("\t.. OTA accepted (auto, on MQTT connect)");
			mqtt.publish("~/~/response/ota/accepted", group);
			ota.mark_firmware_as_valid();   // clears ota_pending, cancels rollback
		#else
			Serial.println("\t.. OTA booted; awaiting manual accept");
			mqtt.publish("~/~/response/ota/awaiting_accept", group);
		#endif
	} else {
		Serial.println("\t.. OTA rolled back — reporting (running the previous image)");
		mqtt.publish("~/~/response/ota/rolled_back", group);
		ota.mark_firmware_as_valid();
	}

	for (int i = 0; i < 3; i++) { mqtt.maintain(); delay(50); }
}
