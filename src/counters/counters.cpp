

#include "counters/counters.h"

#include "Arduino.h"
#include "Preferences.h"

static Preferences _prefs;


Counters::Counters() {
}


int16_t Counters::get(const char* key, int16_t default_value) {
    _prefs.begin("counters");

    int16_t value;
    if (_prefs.isKey(key)) {
        value = _prefs.getShort(key, default_value);
    } else {
        _prefs.putShort(key, default_value);
        value = default_value;
    }

    _prefs.end();
    return value;
}


int16_t Counters::increment(const char* key) {
    _prefs.begin("counters");

    int16_t count = 0;
    if (_prefs.isKey(key)) {
        count = _prefs.getShort(key, 0);
        count++;
        _prefs.putShort(key, count);
        Serial.print("\t#### '");
        Serial.print(key);
        Serial.print("' incremented to: ");
        Serial.println(count);
    } else {
        Serial.print("\tno '");
        Serial.print(key);
        Serial.println("' key found, so creating the key and defaulting to 'one'");
        _prefs.putShort(key, 1);
        count = 1;
    }

    _prefs.end();
    return count;
}


int16_t Counters::decrement(const char* key) {
    _prefs.begin("counters");

    int16_t count = 0;
    if (_prefs.isKey(key)) {
        count = _prefs.getShort(key, 0);
        if (count > 0) {
            count--;
            _prefs.putShort(key, count);
            Serial.print("\t#### '");
            Serial.print(key);
            Serial.print("' decremented to: ");
            Serial.println(count);
        } else {
            Serial.print("\t'");
            Serial.print(key);
            Serial.println("' already at minimum value: 0");
        }
    } else {
        Serial.print("\tno '");
        Serial.print(key);
        Serial.println("' key found, so creating with value: 0");
        _prefs.putShort(key, 0);
    }

    _prefs.end();
    return count;
}


int16_t Counters::reset(const char* key, int16_t reset_value) {
    _prefs.begin("counters");

    _prefs.putShort(key, reset_value);
    Serial.print("\t#### '");
    Serial.print(key);
    Serial.print("' reset to: ");
    Serial.println(reset_value);

    _prefs.end();
    return reset_value;
}


int16_t Counters::set(const char* key, int16_t set_value) {
    _prefs.begin("counters");

    _prefs.putShort(key, set_value);
    Serial.print("\t#### '");
    Serial.print(key);
    Serial.print("' set to: ");
    Serial.println(set_value);

    _prefs.end();
    return set_value;
}


Counters counters;
