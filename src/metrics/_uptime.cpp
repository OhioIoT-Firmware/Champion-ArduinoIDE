

#include "metrics/metrics.h"

#include "Arduino.h"


// divide millis by 1000 so uint32 uptime in seconds will not roll over for decades


void Metrics::_check_uptime(void) {

	unsigned long seconds = millis() / 1000UL;
	ultoa(seconds, uptime_s, 10);

}
