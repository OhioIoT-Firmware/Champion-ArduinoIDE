

#include "ota/ota.h"
#include "Arduino.h"

#include <esp_ota_ops.h>


#include "Preferences.h"
static Preferences _prefs;


void OTA::set_ota_pending() {

    // after a rollback the old image is already valid so partition state looks like a normal boot  ota_pending survives in nvs

    _prefs.begin("ota", false);
    _prefs.putBool("ota_pending", true);
    _prefs.end();

}


void OTA::mark_firmware_as_valid() {
    _prefs.begin("ota", false);
    if (_prefs.isKey("ota_pending")) {
        if (_prefs.remove("ota_pending")) {
            Serial.println("\t'ota_pending' key removed successfully.");
        } else {
            Serial.println("\txx failed to remove 'ota_pending' key.");
        }
    } else {
        Serial.println("\t'ota_pending' key not found, nothing to remove.");
    }
    _prefs.end();

    esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();
    if (err != ESP_OK) {    Serial.print("\txx failed to mark app as valid: "); Serial.println(esp_err_to_name(err)); } 
    else {                  Serial.println("\tfirmware marked as valid");    }

}


// accept on mqtt connect or a command if require_manual_firmware_accept is set


void OTA::rollback_and_reboot() {
    Serial.println("\tCALLING FOR ROLLBACK ---\n\n");

    set_ota_pending();

    esp_err_t err = esp_ota_mark_app_invalid_rollback_and_reboot();

    // if rollback did not reboot do not leave the device armed
    Serial.print("\txx failed to mark app as invalid and reboot: ");
    Serial.println(esp_err_to_name(err));
}


void OTA::rollback_if_not_verified_within_time() {

    
    if (_need_to_check_rollback_once) {
        if (millis()-_rollback_timer > _rollback_threshold) {

            _log_ota_status();

            bool needs_rollback = OTA::_update_is_pending_validation();          

            if (needs_rollback) {
                Serial.println("\t  xx running partition has not yet been marked as valid..");
                rollback_and_reboot();
            } else {
                Serial.println("\t  .. either we haven't yet done ota, or the last ota has already been validated");
            }

            _need_to_check_rollback_once = false;

        }
    }
}


bool OTA::_update_is_pending_validation() {
    bool status = false;
    if (!_prefs.begin("ota", true)) {
        return false;
    }
    if (_prefs.isKey("ota_pending")) {
        status = _prefs.getBool("ota_pending", false);
    } 
    _prefs.end();
    return status;
}


void OTA::save_ota_group(const char * group_name) {
    if (!group_name) return;
    _prefs.begin("ota", false);
    _prefs.putString("ota_group", group_name);
    _prefs.end();
}


const char * OTA::get_ota_group() {
    _ota_group[0] = '\0';
    if (!_prefs.begin("ota", true)) return _ota_group;
    if (_prefs.isKey("ota_group")) {
        _prefs.getString("ota_group", _ota_group, sizeof(_ota_group));
    }
    _prefs.end();
    return _ota_group;
}


bool OTA::ota_was_pending_on_boot() {
    return _update_is_pending_validation();
}


// after a rollback the bootloader marks the bad image aborted or invalid
bool OTA::was_rolled_back() {

    const esp_partition_t * next = esp_ota_get_next_update_partition(NULL);
    if (!next) {
        Serial.println("\t[was_rolled_back] no next-update partition found -> false");
        return false;
    }
    Serial.print("\t[was_rolled_back] next-update partition: ");
    Serial.print(next->label);
    Serial.print(" (offset 0x");
    Serial.print(next->address, HEX);
    Serial.println(")");

    esp_ota_img_states_t next_state;
    esp_err_t err = esp_ota_get_state_partition(next, &next_state);
    if (err != ESP_OK) {
        Serial.print("\t[was_rolled_back] could not read partition state: ");
        Serial.print(esp_err_to_name(err));
        Serial.println(" -> false");
        return false;
    }

    const char * state_name = "UNKNOWN";
    switch (next_state) {
        case ESP_OTA_IMG_NEW:            state_name = "NEW";            break;
        case ESP_OTA_IMG_PENDING_VERIFY: state_name = "PENDING_VERIFY"; break;
        case ESP_OTA_IMG_VALID:          state_name = "VALID";          break;
        case ESP_OTA_IMG_INVALID:        state_name = "INVALID";        break;
        case ESP_OTA_IMG_ABORTED:        state_name = "ABORTED";        break;
        case ESP_OTA_IMG_UNDEFINED:      state_name = "UNDEFINED";      break;
        default: break;
    }
    Serial.print("\t[was_rolled_back] next-update partition state: ");
    Serial.println(state_name);

    bool rolled_back = (next_state == ESP_OTA_IMG_ABORTED ||
                        next_state == ESP_OTA_IMG_INVALID);

    Serial.print("\t[was_rolled_back] verdict: ");
    Serial.println(rolled_back ? "ROLLED BACK" : "accepted (not rolled back)");

    return rolled_back;
}
