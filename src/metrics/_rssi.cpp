

#include "metrics/metrics.h"
#include "Arduino.h"

#include <WiFi.h>


void Metrics::_check_rssi(void) {

	int32_t spot = WiFi.RSSI();
	itoa(spot, spot_rssi, 10);

}
