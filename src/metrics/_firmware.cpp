

#include "metrics/metrics.h"

#include "Arduino.h"
#include <esp_arduino_version.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#if ESP_ARDUINO_VERSION_MAJOR >= 3
#include <esp_app_desc.h>
#endif


// this is the hash of the running bytes not the bin file so sha256sum of the bin will not match


void Metrics::_check_firmware(void) {

	// gather the timestamp first so it is set even if the hash read fails
	// core 3 renamed this so drop the else once core 2 support ends
#if ESP_ARDUINO_VERSION_MAJOR >= 3
	const esp_app_desc_t * desc = esp_app_get_description();
#else
	const esp_app_desc_t * desc = esp_ota_get_app_description();
#endif
	size_t built_len = strlcpy(fw_built, desc->date, sizeof(fw_built));
	built_len = strlcat(fw_built, " ", sizeof(fw_built));
	built_len = strlcat(fw_built, desc->time, sizeof(fw_built));
	if (built_len >= sizeof(fw_built)) {
		Serial.println("\txx fw_built timestamp truncated");
	}

	uint8_t raw[32] = {0};

	esp_err_t err = esp_partition_get_sha256(esp_ota_get_running_partition(), raw);

	if (err != ESP_OK) {
		strlcpy(fw_hash, "unknown", sizeof(fw_hash));
		Serial.print("\t   - fw_hash: unavailable (");
		Serial.print(esp_err_to_name(err));
		Serial.println(")");
		return;
	}

	const char * hex = "0123456789abcdef";
	for (int i = 0; i < 32; i++) {
		size_t offset = (size_t)i * 2;
		if (offset + 2 >= sizeof(fw_hash)) {
			Serial.println("\txx fw_hash truncated");
			break;
		}
		fw_hash[offset]     = hex[(raw[i] >> 4) & 0x0F];
		fw_hash[offset + 1] = hex[raw[i] & 0x0F];
	}
	fw_hash[64] = '\0';

}
