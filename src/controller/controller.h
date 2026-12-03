

#pragma once

#include <stdint.h>

#include "mqtt/mqtt.h"
#include "router/router.h"
#include "power/power.h"
#include "provisioner/provisioner.h"
#include "settings/settings.h"


class Controller {

	public:

		Controller();

		void setup(const char *, const char *);		// if we're using provisioner, we don't need to provide wifi credentials
		void setup(const char *, const char *, const char *, const char *);				

		void loop();

	private:

		void _handle_ota_reporting();
		void _report_boot_ota_outcome();
		bool _boot_outcome_reported = false;

		void _publish_settings_snapshot();
		bool _settings_snapshot_sent = false;

};


extern Controller controller;
