// NodeMCU-Simulator: Teile des ESP8266-SDK (user_interface.h)
#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void os_timer_func_t(void* timer_arg);
typedef void ETSTimerFunc(void* timer_arg);

typedef struct _ETSTIMER_
{
	struct _ETSTIMER_* timer_next;
	uint32_t timer_expire;     // naechster Ablauf in ms (millis())
	uint32_t timer_period;     // 0 = einmalig
	ETSTimerFunc* timer_func;
	void* timer_arg;
} ETSTimer;

typedef ETSTimer os_timer_t;

// Software-Timer laufen im Simulator zwischen den loop()-Durchlaeufen sowie in delay() und yield()
void os_timer_setfn(os_timer_t* ptimer, os_timer_func_t* pfunction, void* parg);
void os_timer_arm(os_timer_t* ptimer, uint32_t milliseconds, bool repeat_flag);
void os_timer_arm_us(os_timer_t* ptimer, uint32_t microseconds, bool repeat_flag);
void os_timer_disarm(os_timer_t* ptimer);

#define ets_timer_setfn os_timer_setfn
#define ets_timer_arm_new(t, ms, rep, isMs) os_timer_arm((t), (ms), (rep))
#define ets_timer_disarm os_timer_disarm

uint32_t system_get_free_heap_size(void);
uint32_t system_get_chip_id(void);
uint32_t system_get_time(void);
uint32_t system_get_rtc_time(void);
void system_restart(void);
const char* system_get_sdk_version(void);
uint8_t system_get_cpu_freq(void);
bool system_update_cpu_freq(uint8_t freq);
void system_soft_wdt_feed(void);
void system_soft_wdt_stop(void);
void system_soft_wdt_restart(void);

#define STATION_IF 0
#define SOFTAP_IF  1
#define NULL_MODE      0
#define STATION_MODE   1
#define SOFTAP_MODE    2
#define STATIONAP_MODE 3

uint8_t wifi_get_opmode(void);
bool wifi_set_opmode(uint8_t opmode);
bool wifi_set_opmode_current(uint8_t opmode);
uint8_t wifi_station_get_connect_status(void);
char* wifi_station_get_hostname(void);
bool wifi_station_set_hostname(const char* name);
bool wifi_set_sleep_type(int type);
int8_t wifi_station_get_rssi(void);

#ifdef __cplusplus
}
#endif
