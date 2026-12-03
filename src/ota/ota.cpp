

#include "ota/ota.h"

#include "Arduino.h"
#include "wifi_tools/serial_mask.h"

#include "esp_https_ota.h"


OTA::OTA() {}

OTA ota;


void OTA::set_ca_cert(const char * cert) {
    // pass a cert with program-long lifetime  a global static or string literal
    _ota_server_certificate = cert;
}


// http_config and the url buffer must outlive the download because esp_https_ota keeps pointers into them
static esp_http_client_config_t _http_config = {};
static char _OTA_HOST[256];


void OTA::initialize() {
    // do not accept at boot  a new image has not reached the broker yet  accept on mqtt connect or a command if require_manual_firmware_accept is set  else rollback_threshold wins
    _rollback_timer = millis();
    _need_to_check_rollback_once = true;
}


bool OTA::update_firmware(const char * group_name, const char * auth_key) {

    // ignore a new request unless idle so an echoed mqtt message cannot start a second ota before reboot
    if (_state != IDLE) {
        Serial.println("\txxx OTA not idle; ignoring new request");
        return false;
    }

    uint32_t free_heap_size     = esp_get_free_heap_size();
    uint32_t min_free_heap_size = esp_get_minimum_free_heap_size();
    Serial.println();
    Serial.print("\tfree heap size = ");
    Serial.print(free_heap_size);
    Serial.print(" \t  min_free_heap_size = ");
    Serial.println(min_free_heap_size);

    const char * key_to_use = auth_key;
    if (!key_to_use || !*key_to_use) {
        #ifdef AUTH_KEY
            key_to_use = AUTH_KEY;
        #else
            Serial.println("\txxx OTA aborted: no auth_key passed in and AUTH_KEY not #defined");
            return false;
        #endif
    }

    if (!group_name || !*group_name) {
        Serial.println("\txxx OTA aborted: missing group_name");
        return false;
    }

    if (!_ota_server_certificate) {
        Serial.println("\txxx OTA aborted: CA cert not set (call ota.set_ca_cert() in setup)");
        return false;
    }

    _OTA_HOST[0] = '\0';
    size_t url_len = strlcpy(_OTA_HOST, OTA_HOST, sizeof(_OTA_HOST));
    url_len = strlcat(_OTA_HOST, "/download/", sizeof(_OTA_HOST));
    url_len = strlcat(_OTA_HOST, group_name, sizeof(_OTA_HOST));
    url_len = strlcat(_OTA_HOST, "?auth_key=", sizeof(_OTA_HOST));
    url_len = strlcat(_OTA_HOST, key_to_use, sizeof(_OTA_HOST));
    if (url_len >= sizeof(_OTA_HOST)) {
        Serial.println("\txxx OTA aborted: download URL is too long");
        return false;
    }

    // save the group only after the url fits so a rejected update does not overwrite the previous group
    save_ota_group(group_name);

    // the http client needs the real key  serial gets a masked copy
    char masked_key[16];
    mask_secret(key_to_use, masked_key, sizeof(masked_key));
    Serial.print("\ttotal url: ");
    Serial.print(OTA_HOST);
    Serial.print("/download/");
    Serial.print(group_name);
    Serial.print("?auth_key=");
    Serial.println(masked_key);
    Serial.println("\n\t.. starting OTA");

    _http_config = {};
    _http_config.url               = _OTA_HOST;
    _http_config.event_handler     = &OTA::_http_event_handler;
    _http_config.timeout_ms        = OTA_SOCKET_TIMEOUT;
    _http_config.keep_alive_enable = true;
    // cert_pem stores a pointer not a copy so the cert must outlive the download
    _http_config.cert_pem          = _ota_server_certificate;

    esp_https_ota_config_t ota_config = {};
    ota_config.http_config = &_http_config;

    esp_https_ota_handle_t handle = nullptr;
    esp_err_t err = esp_https_ota_begin(&ota_config, &handle);
    if (err != ESP_OK) {
        Serial.print("\txxx esp_https_ota_begin failed: ");
        Serial.print(esp_err_to_name(err));
        Serial.print(" (0x");
        Serial.print(err, HEX);
        Serial.println(")");
        _state = FAILED;
        return false;
    }

    _ota_handle      = (void *) handle;
    _percent         = 0;
    _ota_start_time  = millis();
    _abort_requested = false;
    _abort_reason    = ABORT_NONE;
    _state           = IN_PROGRESS;

    Serial.println("\t.. OTA started (non-blocking); progress will report from check()");
    return true;
}


void OTA::check() {

    if (_state != IN_PROGRESS) return;

    // a trickle download never trips the per-read timeout so check the total budget here
    if (!_abort_requested && (millis() - _ota_start_time) > OTA_MAX_DURATION) {
        Serial.println("\n\txxx OTA exceeded OTA_MAX_DURATION — aborting");
        _abort_requested = true;
        _abort_reason    = ABORT_TIMEOUT;
    }

    // tear down the handle only in check so it never races perform
    if (_abort_requested) {
        _abort_requested = false;
        esp_https_ota_abort((esp_https_ota_handle_t) _ota_handle);
        _ota_handle = nullptr;
        _percent    = 0;
        _state      = ABORTED;
        Serial.println();
        Serial.println();
        Serial.print("--- OTA ABORTED (");
        Serial.print(get_abort_reason());
        Serial.println(") ---");
        return;
    }

    esp_err_t err = esp_https_ota_perform((esp_https_ota_handle_t) _ota_handle);
    if (err == ESP_ERR_HTTPS_OTA_IN_PROGRESS) return;

    esp_err_t finish_err = esp_https_ota_finish((esp_https_ota_handle_t) _ota_handle);
    _ota_handle = nullptr;

    if (err == ESP_OK && finish_err == ESP_OK) {
        Serial.println("\n\n--- OTA SUCCESS ---\n");
        set_ota_pending();
        _state = SUCCESS;
    } else {
        Serial.println();
        Serial.println();
        Serial.print("OTA FAILED: perform=");
        Serial.print(esp_err_to_name(err));
        Serial.print(" finish=");
        Serial.println(esp_err_to_name(finish_err));
        _state = FAILED;
    }
}


void OTA::acknowledge() {
    if (_state == SUCCESS || _state == FAILED || _state == ABORTED) {
        _state        = IDLE;
        _percent      = 0;
        _abort_reason = ABORT_NONE;
    }
}


void OTA::abort() {
    if (_state == IN_PROGRESS) {
        Serial.println("\n\txxx OTA manual abort requested");
        _abort_requested = true;
        _abort_reason    = ABORT_MANUAL;
    } else {
        Serial.println("\n\txxx OTA abort ignored — nothing in progress");
    }
}


const char * OTA::get_abort_reason() {
    switch (_abort_reason) {
        case ABORT_MANUAL:  return "manual";
        case ABORT_TIMEOUT: return "timeout";
        default:            return "";
    }
}
