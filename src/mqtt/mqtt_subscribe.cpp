

#include "mqtt/mqtt.h"
#include "Arduino.h"


// never subscribe to a chopped topic
static bool _topic_fits(char * topic, size_t topic_len, const char * name, const char * suffix) {
    const char * n = name ? name : "";
    size_t wrote = strlcpy(topic, "~/", topic_len);
    wrote = strlcat(topic, n, topic_len);
    wrote = strlcat(topic, suffix, topic_len);
    if (wrote >= topic_len) {
        Serial.print("\txx namespace topic too long — skipped: ");
        Serial.println(n);
        return false;
    }
    return true;
}


void Mqtt::set_subscriptions(const char ** topics) {
    _subscription_list = topics;
}

void Mqtt::set_std_subscriptions(const char ** topics) {
    _std_subscription_list = topics;
}

void Mqtt::set_command_namespaces(const char ** groups) {
    _command_namespaces = groups;
}

void Mqtt::set_settings_namespaces(const char ** groups) {
    _settings_namespaces = groups;
}


void Mqtt::_subscribe_one(const char * topic) {
    char topic_build[MQTT_TOPIC_BUF];
    if (!_build_topic(topic, topic_build, sizeof(topic_build))) return;

    Serial.print("\t.. subscribing to: ");
    Serial.println(topic_build);

    _mqtt_client.subscribe(topic_build);
}


void Mqtt::_subscribe_to_all() {

    // subscribe standard topics first so they still go in if the user list is not installed yet
    if (_std_subscription_list != nullptr) {
        for (int i=0; _std_subscription_list[i] != nullptr; i++) {
            _subscribe_one(_std_subscription_list[i]);
        }
    }

    if (_subscription_list != nullptr) {
        for (int i=0; _subscription_list[i] != nullptr; i++) {
            _subscribe_one(_subscription_list[i]);
        }
    }

    char topic[80];
    if (_command_namespaces != nullptr) {
        for (int i=0; _command_namespaces[i] != nullptr; i++) {
            if (_topic_fits(topic, sizeof(topic), _command_namespaces[i], "/command/+")) {
                _subscribe_one(topic);
            }
            if (_topic_fits(topic, sizeof(topic), _command_namespaces[i], "/command/+/+")) {
                _subscribe_one(topic);
            }
        }
    }

    if (_settings_namespaces != nullptr) {
        for (int i=0; _settings_namespaces[i] != nullptr; i++) {
            if (_topic_fits(topic, sizeof(topic), _settings_namespaces[i], "/settings/+")) {
                _subscribe_one(topic);
            }
        }
    }

    Serial.println();
}
