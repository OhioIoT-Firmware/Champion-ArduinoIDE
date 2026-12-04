

#pragma once

// skip tls and broker login
#ifdef ALLOW_INSECURE_MQTT
    #include <WiFiClient.h>
#else
    #include <WiFiClientSecure.h>
#endif

#include <PubSubClient.h>
#include <stddef.h>

#define MQTT_RETRY_INTERVAL 5000    // ms between mqtt connect tries
#define MQTT_CLIENT_ID_LEN 24

// expanded topic buffer  longer topics are dropped
#define MQTT_TOPIC_BUF 180
// pubsubclient packet size  a define in the sketch alone does not reach this module
#ifndef MQTT_BUFFER_SIZE
#define MQTT_BUFFER_SIZE 1024
#endif

using MessageHandler    = void (*)(char *, char *);
using StdMessageHandler = bool (*)(char *, char *);

class Mqtt {

    public:

        Mqtt();

        void setup(const char *, int, const char *, const char *, const char *, const char *);

        void maintain();

        void report_disconnect();

        bool is_connected = false;

        bool has_username() const { return _username[0] != '\0'; }

		bool matches(const char * topic, const char * pattern);

        void publish(const char *, const char *);
        void publish(const char *, float);
        void publish(const char *, int);
		void publish(const char *, bool);
        void publish(const char *);

        void publish_namespaces();

        void set_subscriptions(const char **);
        void set_std_subscriptions(const char **);
        void set_command_namespaces(const char **);
        void set_settings_namespaces(const char **);

        void set_callback(MessageHandler);
        void set_std_callback(StdMessageHandler);

    private:

        #ifdef ALLOW_INSECURE_MQTT
            WiFiClient _wifi_client;
        #else
            WiFiClientSecure _wifi_client;
        #endif
                
        
        PubSubClient _mqtt_client;

        bool _build_topic(const char * topic, char * output, size_t output_len);
        
        unsigned long _retry_timer = 0;
        bool _is_first_connect = true;

        char _device_id[MQTT_CLIENT_ID_LEN] = {};
        char _username[33] = {};
        char _password[33] = {};

        void _publish(const char *, const char *);

        const char ** _subscription_list     = nullptr;
        const char ** _std_subscription_list = nullptr;
        const char ** _command_namespaces    = nullptr;
        const char ** _settings_namespaces   = nullptr;

        void _subscribe_to_all();
        void _subscribe_one(const char * topic);

        MessageHandler    _stored_handler = nullptr;
        StdMessageHandler _std_handler    = nullptr;
        static void _callback_wrapper(char *, byte *, unsigned int);

};

extern Mqtt mqtt;
