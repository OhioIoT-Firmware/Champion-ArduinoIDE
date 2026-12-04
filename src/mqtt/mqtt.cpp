

#include "mqtt/mqtt.h"
#include "Arduino.h"


// a chopped password or client id would be a different credential so it is not used
static bool _copy_or_drop(char * dest, size_t dest_len, const char * src, const char * label) {
    if (dest == nullptr || dest_len == 0) return false;
    if (src == nullptr) src = "";
    size_t copied = strlcpy(dest, src, dest_len);
    if (copied >= dest_len) {
        Serial.print("\txx ");
        Serial.print(label);
        Serial.print(" is too long (max ");
        Serial.print(dest_len - 1);
        Serial.println(" characters) — not used");
        dest[0] = '\0';
        return false;
    }
    return true;
}


Mqtt::Mqtt() {}

Mqtt mqtt;

void Mqtt::setup(const char * mqtt_host, int mqtt_port, const char * username, const char * password, const char * device_id, const char * ca_cert) {

	// setcacert stores a pointer not a copy so the cert must have program-long lifetime  never pass a local buffer

    #ifndef ALLOW_INSECURE_MQTT
        _wifi_client.setCACert(ca_cert);
    #endif

    _mqtt_client.setClient(_wifi_client);
    _mqtt_client.setServer(mqtt_host, mqtt_port);
    _copy_or_drop(_device_id, sizeof(_device_id), device_id, "device id");
    // username is kept in insecure mode so topics still match the cloud
    _copy_or_drop(_username, sizeof(_username), username, "mqtt username");
    _copy_or_drop(_password, sizeof(_password), password, "mqtt password");

    // set the packet size before connect  doing it after can leave publish refusing messages
    if (_mqtt_client.setBufferSize(MQTT_BUFFER_SIZE)) {
    } else {
        Serial.print("\txx mqtt packet buffer stayed at ");
        Serial.print((unsigned)_mqtt_client.getBufferSize());
        Serial.print(" bytes (wanted ");
        Serial.print((unsigned)MQTT_BUFFER_SIZE);
        Serial.println("). Messages larger than that will be dropped.");
    }

}

void Mqtt::maintain() {

    if (!_mqtt_client.connected() || !is_connected) {

        is_connected = false;

        if (_is_first_connect || millis() - _retry_timer >= MQTT_RETRY_INTERVAL) {
            Serial.println("\tmqtt connecting...");

            // insecure means no login  the username is still used in topics
            #ifdef ALLOW_INSECURE_MQTT
                bool connected = _mqtt_client.connect(_device_id);
            #else
                // no username means no login so send neither
                const char * user = has_username() ? _username : nullptr;
                const char * pass = has_username() ? _password : nullptr;
                bool connected = _mqtt_client.connect(_device_id, user, pass);
            #endif

            if (connected) {
                Serial.println("\tmqtt connected...\n");
                is_connected = true;
                _subscribe_to_all();

            } else {
                is_connected = false;
                _retry_timer = millis();
                Serial.print("\txx failed to connect to mqtt, rc=");
                Serial.println(_mqtt_client.state());
                Serial.print("\t   next try in ");
                Serial.print(MQTT_RETRY_INTERVAL);
                Serial.println(" ms");
            }

			_is_first_connect = false;
        }

    } else {
        _mqtt_client.loop();
    }
  
}


void Mqtt::report_disconnect() {
    is_connected = false;
}


// append n characters  returns false if the result would not fit
static bool _append_n(char * output, size_t output_len, size_t * wrote, const char * src, size_t n) {
	if (output == nullptr || wrote == nullptr) return false;
	if (*wrote + n >= output_len) return false;
	for (size_t i = 0; i < n; i++) output[(*wrote)++] = src[i];
	output[*wrote] = '\0';
	return true;
}


// leave output empty when the topic does not fit so we never publish or subscribe to a chopped topic
// leading ~/ is the username  leading ~/~/ is username/device  @ as a whole segment is the device id
bool Mqtt::_build_topic(const char * topic, char * output, size_t output_len) {
	if (output == nullptr || output_len == 0) return false;
	output[0] = '\0';

	if (topic == nullptr) {
		Serial.println("\txx topic missing — not used");
		return false;
	}

	const char * rest = topic;
	size_t wrote = 0;

	if (topic[0] == '~' && topic[1] == '/' && topic[2] == '~' && topic[3] == '/') {
		rest = topic + 4;
		if (has_username()) {
			wrote = strlcpy(output, _username, output_len);
			wrote = strlcat(output, "/", output_len);
		}
		wrote = strlcat(output, _device_id, output_len);
		wrote = strlcat(output, "/", output_len);
	} else if (topic[0] == '~' && topic[1] == '/') {
		rest = topic + 2;
		if (has_username()) {
			wrote = strlcpy(output, _username, output_len);
			wrote = strlcat(output, "/", output_len);
		} else {
			// no username so the leading ~/ is dropped
			wrote = 0;
		}
	} else {
		wrote = 0;
	}

	if (wrote >= output_len) {
		Serial.print("\txx topic too long — not used: ");
		Serial.println(topic);
		output[0] = '\0';
		return false;
	}

	// replace @ only when it is a whole segment  temp@desk stays literal
	const char * p = rest;
	while (*p) {
		const char * start = p;
		while (*p && *p != '/') p++;
		size_t seglen = (size_t)(p - start);
		const char * piece = start;
		size_t piecelen = seglen;
		if (seglen == 1 && start[0] == '@') {
			piece = _device_id;
			piecelen = strlen(_device_id);
		}
		if (!_append_n(output, output_len, &wrote, piece, piecelen)) {
			Serial.print("\txx topic too long — not used: ");
			Serial.println(topic);
			output[0] = '\0';
			return false;
		}
		if (*p == '/') {
			if (!_append_n(output, output_len, &wrote, "/", 1)) {
				Serial.print("\txx topic too long — not used: ");
				Serial.println(topic);
				output[0] = '\0';
				return false;
			}
			p++;
		}
	}

	return true;
}


bool Mqtt::matches(const char * topic, const char * pattern) {
	if (topic == nullptr) return false;
	char expanded[MQTT_TOPIC_BUF];
	if (!_build_topic(pattern, expanded, sizeof(expanded))) return false;
	return strcmp(topic, expanded) == 0;
}
