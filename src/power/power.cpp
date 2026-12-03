
#include "power/power.h"
#include "Arduino.h"

#include <WiFi.h>

#include "esp_sleep.h"
#include "esp_pm.h"
#include "esp_wifi.h"
#include "esp_idf_version.h"


Power::Power() {}

Power power;


void Power::save() {

	// cpu at 80 mhz  delay becomes light sleep  wifi and mqtt stay up


	int cpu_mhz = 80;
	
	setCpuFrequencyMhz(cpu_mhz);

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
	esp_pm_config_t       pm_config = {        // idf 5 is core 3
#else
	esp_pm_config_esp32_t pm_config = {        // idf 4 is core 2
#endif
		.max_freq_mhz       = cpu_mhz,
		.min_freq_mhz       = cpu_mhz,
		.light_sleep_enable = true
	};
	esp_pm_configure(&pm_config);

	WiFi.setSleep(WIFI_PS_MIN_MODEM);

}


void Power::sleep(uint32_t seconds) {

	// deep sleep never returns  waking is a full reboot

    delay(100);                      // let any pending tx flush before we tear down

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    esp_sleep_enable_timer_wakeup((uint64_t)seconds * 1000000ULL);
    esp_deep_sleep_start();
}
