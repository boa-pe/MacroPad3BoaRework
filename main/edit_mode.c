#include "edit_mode.h"
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "esp_timer.h"
#include "esp_log.h"

static const char *TAG = "edit";

#define IDLE_US ((int64_t)EDIT_IDLE_S * 1000000)

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static bool s_on;
static int64_t s_last_use;

void edit_mode_init(void) { s_on = false; }

/* caller holds s_mux; turns the mode off once the idle time has run out */
static bool check_locked(int64_t now, bool *expired)
{
    if (s_on && now - s_last_use > IDLE_US) {
        s_on = false;
        *expired = true;
    }
    return s_on;
}

void edit_mode_enter(void)
{
    taskENTER_CRITICAL(&s_mux);
    s_on = true;
    s_last_use = esp_timer_get_time();
    taskEXIT_CRITICAL(&s_mux);
    ESP_LOGI(TAG, "edit mode on (encoder button held)");
}

void edit_mode_exit(void)
{
    taskENTER_CRITICAL(&s_mux);
    bool was = s_on;
    s_on = false;
    taskEXIT_CRITICAL(&s_mux);
    if (was) ESP_LOGI(TAG, "edit mode off (logout)");
}

bool edit_mode_active(int *remaining_s)
{
    bool expired = false;
    int64_t now = esp_timer_get_time();
    taskENTER_CRITICAL(&s_mux);
    bool on = check_locked(now, &expired);
    int64_t left = on ? (s_last_use + IDLE_US - now) / 1000000 : 0;
    taskEXIT_CRITICAL(&s_mux);
    if (expired) ESP_LOGI(TAG, "edit mode off (web UI idle)");
    if (remaining_s) *remaining_s = left > 0 ? (int)left : 0;
    return on;
}

bool edit_mode_touch(void)
{
    bool expired = false;
    int64_t now = esp_timer_get_time();
    taskENTER_CRITICAL(&s_mux);
    bool on = check_locked(now, &expired);
    if (on) s_last_use = now;
    taskEXIT_CRITICAL(&s_mux);
    if (expired) ESP_LOGI(TAG, "edit mode off (web UI idle)");
    return on;
}
