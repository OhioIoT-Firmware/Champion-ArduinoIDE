

#include "router/router.h"

#include "Arduino.h"
#include "mqtt/mqtt.h"


Router::Router() {}

Router router;


void Router::set_settings_handler(SettingsHandler h)   { _settings_handler      = h; }
void Router::set_command_handler(CommandHandler h)     { _command_handler       = h; }
void Router::set_ota_handler(OtaStartHandler h)        { _ota_handler           = h; }
void Router::set_clear_counter_handler(TrackedActionHandler h){ _clear_counter_handler = h; }
void Router::set_restart_handler(TrackedActionHandler h)      { _restart_handler       = h; }
void Router::set_ota_abort_handler(ActionHandler h)    { _ota_abort_handler     = h; }
void Router::set_ota_accept_handler(ActionHandler h)   { _ota_accept_handler    = h; }
void Router::set_ota_rollback_handler(ActionHandler h) { _ota_rollback_handler  = h; }


bool Router::main_handler(char* topic, char* payload) {


	Serial.print("\n\t### Message:");
	router._print_message(topic, payload);

    int first = mqtt.has_username() ? 2 : 1;

	char third_elem[40], fourth_elem[40], fifth_elem[40], error[128];
    router._get_segment(topic, first, third_elem, sizeof(third_elem));
    router._get_segment(topic, first + 1, fourth_elem, sizeof(fourth_elem));
    router._get_segment(topic, first + 2, fifth_elem, sizeof(fifth_elem));


		if (strcmp(third_elem, "settings") == 0) {
			Serial.println("\t@@ got a settings update");
			if (router._settings_handler) {
				router._settings_handler(fourth_elem, payload);
				return true;
			}
		}


		if (strcmp(third_elem, "command") == 0) {
			Serial.println("\t@@ got a command");

			error[0] = '\0';
			bool claimed = false;

			if (router._command_handler) {
				claimed = router._command_handler(fourth_elem, payload, error);
			}

			if (claimed) {

				bool succeeded = (error[0] == '\0');

				char response_topic[100];
				const char * outcome = succeeded ? "success" : "fail";
				size_t wrote = strlcpy(response_topic, "~/~/response/command/", sizeof(response_topic));
				if (fifth_elem[0]) {
					wrote = strlcat(response_topic, fifth_elem, sizeof(response_topic));
					wrote = strlcat(response_topic, "/", sizeof(response_topic));
				}
				wrote = strlcat(response_topic, outcome, sizeof(response_topic));
				if (wrote >= sizeof(response_topic)) {
					Serial.println("\txx command response topic too long — not published");
				} else {
					mqtt.publish(response_topic, succeeded ? "" : error);
				}
				return true;
			} else {
				Serial.println("comamnd not claimed by the device");
			}
		}



		if (strcmp(third_elem, "ota") == 0) {
			Serial.println("\t@@ got an OTA update");
			if (router._ota_handler) {
				router._ota_handler(fourth_elem, payload);
				return true;
			}
		}



		if (strcmp(third_elem, "clear_counters") == 0) {
			if (router._clear_counter_handler) {
				router._clear_counter_handler(fourth_elem);
				return true;
			}
		}


		if (strcmp(third_elem, "restart") == 0) {
			if (router._restart_handler) {
				router._restart_handler(fourth_elem);
				return true;
			}
		}


	// single-segment ota lifecycle topics must not collide with ~/~/ota/{group}

		if (strcmp(third_elem, "ota_abort") == 0) {
			if (router._ota_abort_handler) {
				router._ota_abort_handler();
				return true;
			}
		}

		if (strcmp(third_elem, "ota_accept") == 0) {
			if (router._ota_accept_handler) {
				router._ota_accept_handler();
				return true;
			}
		}

		if (strcmp(third_elem, "ota_rollback") == 0) {
			if (router._ota_rollback_handler) {
				router._ota_rollback_handler();
				return true;
			}
		}



	return false;

}
