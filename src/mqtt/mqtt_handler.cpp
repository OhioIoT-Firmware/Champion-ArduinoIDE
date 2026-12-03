

#include "mqtt/mqtt.h"
#include "Arduino.h"


void Mqtt::set_callback(MessageHandler handler) {
    _stored_handler = handler;
    _mqtt_client.setCallback(_callback_wrapper);
}

void Mqtt::set_std_callback(StdMessageHandler handler) {
    _std_handler = handler;
    _mqtt_client.setCallback(_callback_wrapper);
}

void Mqtt::_callback_wrapper(char * topic, byte * payload, unsigned int length) {
    if (payload == nullptr) length = 0;
    // static not a stack array so a large mqtt_buffer_size cannot blow the loop task stack
    static char message[MQTT_BUFFER_SIZE];
    if (length >= sizeof(message)) {
        Serial.print("\txx incoming mqtt message truncated from ");
        Serial.print(length);
        Serial.print(" to ");
        Serial.print(sizeof(message) - 1);
        Serial.println(" bytes");
        length = sizeof(message) - 1;
    }
    if (length > 0) memcpy(message, payload, length);
    message[length] = 0;

    if (mqtt._std_handler != nullptr) {
        if (mqtt._std_handler(topic, message)) return;
    }

    if (mqtt._stored_handler != nullptr) {
        mqtt._stored_handler(topic, message);
    }
}
