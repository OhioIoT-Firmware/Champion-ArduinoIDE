

#include "ota/ota.h"

#include "Arduino.h"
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
            // auth cookie and location headers can carry the key so they are not logged
            if (strcasecmp(evt->header_key, "Authorization") != 0
                && strcasecmp(evt->header_key, "Cookie") != 0
                && strcasecmp(evt->header_key, "Set-Cookie") != 0
                && strcasecmp(evt->header_key, "Location") != 0) {
                Serial.print(">> header: ");
                Serial.print(evt->header_key);
                Serial.print(": ");
                Serial.println(evt->header_value);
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
