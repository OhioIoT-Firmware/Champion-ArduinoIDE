

#include "ota/ota.h"

#include "Arduino.h"
#include "wifi_tools/serial_mask.h"
#include "esp_http_client.h"


esp_err_t OTA::_http_event_handler(esp_http_client_event_t * evt) {
    static int total_bytes    = 0;
    static int bytes_received = 0;
    static int last_percent   = -1;

    switch (evt->event_id) {
        case HTTP_EVENT_ERROR:
            Serial.println("xxx http event error");
            break;

        case HTTP_EVENT_ON_CONNECTED:
            Serial.println(">> connected ..");
            total_bytes    = 0;
            bytes_received = 0;
            last_percent   = -1;
            ota._percent   = 0;
            break;

        case HTTP_EVENT_HEADER_SENT:
            Serial.println(">> header sent ..");
            break;

        case HTTP_EVENT_ON_HEADER:
            // mask authorization cookie and anything named like a token
            if (name_is_secret(evt->header_key)) {
                char masked[16];
                mask_secret(evt->header_value, masked, sizeof(masked));
                Serial.print(">> header: ");
                Serial.print(evt->header_key);
                Serial.print(": ");
                Serial.println(masked);
            } else {
                // a redirect location can echo the download url including auth_key
                char scrubbed[256];
                if (evt->header_value && mask_text_secrets(evt->header_value, scrubbed, sizeof(scrubbed))) {
                    Serial.print(">> header: ");
                    Serial.print(evt->header_key);
                    Serial.print(": ");
                    Serial.println(scrubbed);
                } else {
                    Serial.print(">> header: ");
                    Serial.print(evt->header_key);
                    Serial.print(": ");
                    Serial.println(evt->header_value);
                }
            }
            if (strcasecmp(evt->header_key, "Content-Length") == 0) {
                total_bytes = atoi(evt->header_value);
            }
            break;

        case HTTP_EVENT_ON_DATA:
            bytes_received += evt->data_len;
            if (total_bytes > 0) {
                int percent = (bytes_received * 100) / total_bytes;
                if (percent != last_percent) {
                    Serial.print("\r\t.. downloading: ");
                    if (percent < 10) Serial.print("  ");
                    else if (percent < 100) Serial.print(" ");
                    Serial.print(percent);
                    Serial.print("%  (");
                    Serial.print(bytes_received);
                    Serial.print(" / ");
                    Serial.print(total_bytes);
                    Serial.print(" bytes)");
                    if (percent == 100) Serial.println();
                    last_percent  = percent;
                    ota._percent  = percent;
                }
            } else {
                Serial.print("\r\t.. downloaded ");
                Serial.print(bytes_received);
                Serial.print(" bytes");
            }
            break;

        case HTTP_EVENT_ON_FINISH:
            Serial.println("\n>> finished ..");
            break;

        case HTTP_EVENT_DISCONNECTED:
            Serial.println(">> disconnected ..");
            break;

        default:
            break;
    }
    return ESP_OK;
}
