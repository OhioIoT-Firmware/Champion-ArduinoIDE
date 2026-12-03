

#pragma once


#include "Arduino.h"


class Events
{
	public:
		Events();

		void load_all();
		void increment(const char *);
		void increment_ram(const char *);
		void flush();
		void reset_all();

		unsigned int starts;
		unsigned int wifi_brown_outs;
		unsigned int wifi_retries;
		unsigned int wifi_drops;
		unsigned int mqtt_reconnects;
		unsigned int mqtt_drops;

	private:

		bool _wifi_retries_dirty = false;
		bool _wifi_drops_dirty   = false;
};

extern Events events;
