

#include "flags/flags.h"
#include "Arduino.h"

#include "Preferences.h"
static Preferences _prefs;


Flags::Flags() {}

Flags flags;


bool Flags::get(const char* key) {
    _prefs.begin("flags");
    bool key_exists = _prefs.isKey(key);
    _prefs.end();
    return key_exists;
}


bool Flags::set(const char* key) {
    _prefs.begin("flags");
    bool success = _prefs.putBool(key, true);
    _prefs.end();
    return success;
}

bool Flags::clear(const char* key) {
    _prefs.begin("flags");
    bool success = (_prefs.remove(key) > 0);
    _prefs.end();
    return success;
}




