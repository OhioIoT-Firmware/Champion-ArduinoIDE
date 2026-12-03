
#pragma once


class Flags {
    public:
        Flags();

			// nvs namespace is flags
			bool get(const char* key);
			bool set(const char* key);
			bool clear(const char* key);


    private:


};


extern Flags flags;
