

#pragma once

#include <stddef.h>


// max setting value length  override with a build flag if needed
#ifndef SETTINGS_BUF_SIZE
	#define SETTINGS_BUF_SIZE 32
#endif

#define SETTINGS_MAX_KEY_LEN	16		// nvs limit is 15 chars plus null
#define SETTINGS_MAX_ROWS		64		// stop if the sentinel row is missing
#define SETTINGS_NAMESPACE		"settings"


struct SettingRow {
	const char *	key;
	char *			buffer;
};


using SettingsChangedHandler = void (*)();
// using SettingsFailureHandler = void (*)(const char *);


class Settings {

	public:

		Settings();


		void begin(SettingRow * table, SettingsChangedHandler on_change);

		float	convert_to_float(const char * buffer);
		float	convert_to_float(const char * buffer, float fallback);
		int		convert_to_int(const char * buffer);
		int		convert_to_int(const char * buffer, int fallback);
		bool	convert_to_bool(const char * buffer);


		bool set(const char * key, const char * value);

		// void set_failure_handler(SettingsFailureHandler);

		int				count();
		const char *	key_at(int index);
		const char *	value_at(int index);

		bool has(const char * key);
		void print();


	private:

		SettingRow *			_table = nullptr;
		int						_count = 0;

		SettingsChangedHandler	_on_change = nullptr;
		// SettingsFailureHandler	_on_failure = nullptr;

		int		_find(const char * key);
		bool	_key_is_valid(const char * key);
		void	_report_failure(const char * buffer, const char * detail);
		const char *	_key_for_buffer(const char * buffer);

};


extern Settings settings;
