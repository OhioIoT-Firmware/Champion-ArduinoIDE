

#pragma once

#include <stdint.h>




class Counters {
    public:
        Counters();

		// uses 'counters' namespace
		int16_t get(const char* key, int16_t default_value = 0);
		int16_t increment(const char* key);
		int16_t decrement(const char* key);
		int16_t reset(const char* key, int16_t reset_value = 0);
		int16_t set(const char* key, int16_t set_value);

	private:

};


extern Counters counters;
