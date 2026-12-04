

#include "router/router.h"

#include "Arduino.h"
#include "mqtt/mqtt.h"


void Router::_print_message(char * topic, char * payload) {
	Serial.print("\ttopic: ");
	Serial.print(topic);
	Serial.print("\t\tpayload: ");

	// the ota route payload is the auth key so it is never printed
	int first = mqtt.has_username() ? 2 : 1;
	char route[40];
	_get_segment(topic, first, route, sizeof(route));
	if (strcmp(route, "ota") == 0) {
		Serial.println("(set)");
		return;
	}
	Serial.println(payload);
}


void Router::_get_segment(char * topic, int index, char * result, size_t result_len) {
    if (result == nullptr || result_len == 0) return;
    result[0] = '\0';
    if (topic == nullptr || index < 0) return;

    size_t max_chars = result_len - 1;
    int topic_pos = 0;
    size_t result_pos = 0;
    bool truncated = false;

    if (index == 0) {
        while (topic[topic_pos] != '\0' && topic[topic_pos] != '/') {
            if (result_pos < max_chars) {
                result[result_pos++] = topic[topic_pos];
            } else {
                truncated = true;
            }
            topic_pos++;
        }
        result[result_pos] = '\0';
        if (truncated) {
            Serial.print("\txx topic segment 0 truncated to ");
            Serial.print((unsigned)max_chars);
            Serial.println(" characters");
        }
        return;
    }

    int current_segment = 0;
    while (topic[topic_pos] != '\0' && current_segment < index) {
        if (topic[topic_pos] == '/') {
            current_segment++;
        }
        topic_pos++;
    }
    if (current_segment < index) {
        return;
    }
    while (topic[topic_pos] != '\0' && topic[topic_pos] != '/') {
        if (result_pos < max_chars) {
            result[result_pos++] = topic[topic_pos];
        } else {
            truncated = true;
        }
        topic_pos++;
    }
    result[result_pos] = '\0';
    if (truncated) {
        Serial.print("\txx topic segment ");
        Serial.print(index);
        Serial.print(" truncated to ");
        Serial.print((unsigned)max_chars);
        Serial.println(" characters");
    }
}
