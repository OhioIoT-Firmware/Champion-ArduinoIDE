

#include "mqtt/mqtt.h"
#include "Arduino.h"


// Copy src into dest, always null-terminated. If src does not fit, dest is
// cleared and a warning is printed — a chopped password or client id would
// be a different credential, so it is not used at all.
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

	// NOTE: setCACert() / cert_pem store the POINTER to this string, not a copy.
	// The cert text must stay alive for the whole connection / OTA download.
	// OHIOIOT_CA_CERT is a global, so it's always safe. Only ever pass a cert
	// with program-long lifetime (global, static, or string literal) — never a
	// local buffer created inside a function, or the pointer goes stale.

    #ifndef ALLOW_INSECURE_MQTT
        _wifi_client.setCACert(ca_cert);
    #endif

    _mqtt_client.setClient(_wifi_client);
    _mqtt_client.setServer(mqtt_host, mqtt_port);
    _copy_or_drop(_device_id, sizeof(_device_id), device_id, "device id");
    // insecure means no login so the username and password are never stored or sent
    #ifdef ALLOW_INSECURE_MQTT
        _username[0] = '\0';
        _password[0] = '\0';
    #else
        _copy_or_drop(_username, sizeof(_username), username, "mqtt username");
        _copy_or_drop(_password, sizeof(_password), password, "mqtt password");
    #endif

    // Before the first connect (that happens later, in maintain). The client
    // allocates 256 bytes in its constructor. setBufferSize is what replaces
    // it, and only when it returns true. Doing this after connect can leave
    // getBufferSize() looking right while publish still refuses the message.
    if (_mqtt_client.setBufferSize(MQTT_BUFFER_SIZE)) {
        // Serial.print("\tmqtt packet buffer: ");
        // Serial.print((unsigned)_mqtt_client.getBufferSize());
        // Serial.println(" bytes");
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

        // we just noticed a drop — was connected last we knew, isn't now.
        // the controller counts drops from is_connected
        is_connected = false;

        // first try after boot runs right away then wait MQTT_RETRY_INTERVAL after a failed try
        // nothing here calls delay so loop() keeps running between tries
        if (_is_first_connect || millis() - _retry_timer >= MQTT_RETRY_INTERVAL) {
            Serial.println("\tmqtt connecting...");

            // no username means no login so send neither
            const char * user = has_username() ? _username : nullptr;
            const char * pass = has_username() ? _password : nullptr;
            bool connected = _mqtt_client.connect(_device_id, user, pass);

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


// use by both publish and subscribe.
// Returns false when the expanded topic does not fit. output is left empty
// so the caller does not publish or subscribe to a chopped topic.
bool Mqtt::_build_topic(const char * topic, char * output, size_t output_len) {
    if (output == nullptr || output_len == 0) return false;
    output[0] = '\0';

    if (topic == nullptr) {
        Serial.println("\txx topic missing — not used");
        return false;
    }

    int wrote;
    if (topic[0] == '~' && topic[1] == '/' && topic[2] == '~' && topic[3] == '/') {
        if (has_username()) {
            wrote = snprintf(output, output_len, "%s/%s/%s", _username, _device_id, topic + 4);
        } else {
            // no username so the topic starts at the device id
            wrote = snprintf(output, output_len, "%s/%s", _device_id, topic + 4);
        }
    } else if (topic[0] == '~' && topic[1] == '/') {
        if (has_username()) {
            wrote = snprintf(output, output_len, "%s/%s", _username, topic + 2);
        } else {
            // no username so the leading ~/ is dropped
            wrote = snprintf(output, output_len, "%s", topic + 2);
        }
    } else {
        wrote = snprintf(output, output_len, "%s", topic);
    }

    if (wrote < 0 || (size_t)wrote >= output_len) {
        Serial.print("\txx topic too long — not used: ");
        Serial.println(topic);
        output[0] = '\0';
        return false;
    }
    return true;
}