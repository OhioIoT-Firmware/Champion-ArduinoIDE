

#pragma once


class Metrics {


	public:
	
		Metrics();
		
		void check_all();
		void check_dynamic();

		char chip_model[20];
		char chip_revision[20];
		char chip_cores[20];
		char cpu_freq[20];
		char flash_chip_size[20];
		char reset_reason[16];

		char fw_hash[65];

		char fw_built[24];

		char free_heap_kb[10];
		char min_free_heap_kb[10];

		char spot_rssi[10];

		char local_IP[20];
		char SSID[33];			// 32-character wifi maximum plus null
		char dns_IP[20];
		char mac_address[20];

		char uptime_s[12];


	private:

		void _check_device(void);
		void _check_firmware(void);
		void _check_memory(void);
		void _check_rssi(void);
		void _check_wifi(void);
		void _check_uptime(void);

};

extern Metrics metrics;
