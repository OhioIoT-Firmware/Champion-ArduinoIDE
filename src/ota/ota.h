

#pragma once

// ms to wait for accept before rolling back
#ifndef ROLLBACK_THRESHOLD
	#define ROLLBACK_THRESHOLD 600000
#endif

// per-read stall timeout in ms not a total deadline
#ifndef OTA_SOCKET_TIMEOUT
	#define OTA_SOCKET_TIMEOUT 10000
#endif

// total ota budget in ms  aborts a trickle that never stalls
#ifndef OTA_MAX_DURATION
	#define OTA_MAX_DURATION 300000
#endif


// https uses the ca cert  http is plain tcp for a local server
#ifndef OTA_HOST
    #define OTA_HOST "https://ota.ohioiot.com"
#endif

#include <esp_err.h>

// forward declare so we do not drag lwip into every translation unit
typedef struct esp_http_client_event esp_http_client_event_t;


class OTA {

    public:
        OTA();

        enum State { IDLE, IN_PROGRESS, SUCCESS, FAILED, ABORTED };

        void initialize();
        void set_ca_cert(const char * cert);
        bool  update_firmware(const char * group_name, const char * auth_key = nullptr);
        void  check();
        void  acknowledge();

        void  abort();

        const char * get_abort_reason();

        State get_state()   { return _state; }
        int   get_percent() { return _percent; }

        void set_ota_pending();
        void mark_firmware_as_valid();
        void rollback_and_reboot();
        void rollback_if_not_verified_within_time();

        void  save_ota_group(const char * group_name);
        const char * get_ota_group();
        bool  ota_was_pending_on_boot();

        bool  was_rolled_back();


    private:

        const char *_ota_server_certificate;

        void _log_ota_status();

        unsigned long _rollback_timer;
        unsigned long _rollback_threshold = ROLLBACK_THRESHOLD;
        bool _need_to_check_rollback_once;
        bool _update_is_pending_validation();

        static esp_err_t _http_event_handler(esp_http_client_event_t * evt);

        State  _state      = IDLE;
        int    _percent    = 0;
        void * _ota_handle = nullptr;

        enum AbortReason { ABORT_NONE, ABORT_MANUAL, ABORT_TIMEOUT };
        bool          _abort_requested = false;
        AbortReason   _abort_reason    = ABORT_NONE;
        unsigned long _ota_start_time  = 0;

        char   _ota_group[64] = {0};

};

extern OTA ota;
