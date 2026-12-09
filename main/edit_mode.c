#include "edit_mode.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_log.h"

static const char *TAG = "edit";

#define IDLE_US  ((int64_t)EDIT_IDLE_S * 1000000)
#define CLAIM_US ((int64_t)EDIT_CLAIM_S * 1000000)

typedef enum { ST_OFF, ST_CLAIMABLE, ST_ON } state_t;

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static state_t s_state;
static int64_t s_since;                       /* claim window start, or last activity once claimed */
static char s_token[EDIT_TOKEN_LEN + 1];

void edit_mode_init(void) { s_state = ST_OFF; s_token[0] = 0; }

/* caller holds s_mux; ends the claim window or the session once its time has run out */
static state_t state_locked(int64_t now, const char **expired)
{
    if (s_state == ST_CLAIMABLE && now - s_since > CLAIM_US) *expired = "nobody claimed it";
    else if (s_state == ST_ON && now - s_since > IDLE_US) *expired = "web UI idle";
    else return s_state;
    s_state = ST_OFF;
    memset(s_token, 0, sizeof(s_token));
    return s_state;
}

/* constant time, so the token can't be guessed character by character */
static bool token_eq(const char *a)
{
    if (!a || strlen(a) != EDIT_TOKEN_LEN) return false;
    uint8_t d = 0;
    for (int i = 0; i < EDIT_TOKEN_LEN; i++) d |= (uint8_t)(a[i] ^ s_token[i]);
    return d == 0;
}

void edit_mode_enter(void)
{
    uint8_t rnd[EDIT_TOKEN_LEN / 2];
    esp_fill_random(rnd, sizeof(rnd));
    char tok[EDIT_TOKEN_LEN + 1];
    for (int i = 0; i < (int)sizeof(rnd); i++) sprintf(tok + 2 * i, "%02x", rnd[i]);

    taskENTER_CRITICAL(&s_mux);
    memcpy(s_token, tok, sizeof(s_token));
    s_state = ST_CLAIMABLE;
    s_since = esp_timer_get_time();
    taskEXIT_CRITICAL(&s_mux);
    ESP_LOGI(TAG, "edit mode: waiting for the web UI to claim it (encoder button held)");
}

bool edit_mode_claimable(void)
{
    const char *expired = NULL;
    int64_t now = esp_timer_get_time();
    taskENTER_CRITICAL(&s_mux);
    bool c = state_locked(now, &expired) == ST_CLAIMABLE;
    taskEXIT_CRITICAL(&s_mux);
    if (expired) ESP_LOGI(TAG, "edit mode off (%s)", expired);
    return c;
}

bool edit_mode_claim(char *token, size_t len)
{
    if (len < EDIT_TOKEN_LEN + 1) return false;
    const char *expired = NULL;
    int64_t now = esp_timer_get_time();
    taskENTER_CRITICAL(&s_mux);
    bool ok = state_locked(now, &expired) == ST_CLAIMABLE;
    if (ok) {
        s_state = ST_ON;
        s_since = now;
        memcpy(token, s_token, EDIT_TOKEN_LEN + 1);
    }
    taskEXIT_CRITICAL(&s_mux);
    if (expired) ESP_LOGI(TAG, "edit mode off (%s)", expired);
    if (ok) ESP_LOGI(TAG, "edit mode on (session claimed)");
    return ok;
}

bool edit_mode_check(const char *token, bool touch, int *remaining_s)
{
    const char *expired = NULL;
    int64_t now = esp_timer_get_time();
    int64_t left = 0;
    taskENTER_CRITICAL(&s_mux);
    bool ok = state_locked(now, &expired) == ST_ON && token_eq(token);
    if (ok) {
        if (touch) s_since = now;
        left = (s_since + IDLE_US - now) / 1000000;
    }
    taskEXIT_CRITICAL(&s_mux);
    if (expired) ESP_LOGI(TAG, "edit mode off (%s)", expired);
    if (remaining_s) *remaining_s = left > 0 ? (int)left : 0;
    return ok;
}

bool edit_mode_exit(const char *token)
{
    taskENTER_CRITICAL(&s_mux);
    bool ok = s_state == ST_ON && token_eq(token);
    if (ok) {
        s_state = ST_OFF;
        memset(s_token, 0, sizeof(s_token));
    }
    taskEXIT_CRITICAL(&s_mux);
    if (ok) ESP_LOGI(TAG, "edit mode off (logout)");
    return ok;
}
