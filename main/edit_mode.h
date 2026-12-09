#pragma once
#include <stdbool.h>
#include <stddef.h>

/*
 * Web UI access mode.
 *
 * Without edit mode the web UI shows nothing but how to get it: no settings, no status. Edit mode is
 * granted by physical access only: hold the encoder button for EDIT_HOLD_MS. That opens a claim
 * window of EDIT_CLAIM_S; the first browser that claims it (the web UI does this by itself) gets a
 * random session token, and from then on only requests carrying that token are let in. Edit mode
 * ends after EDIT_IDLE_S without user activity in that session, with Logout, on reboot, or when the
 * button is held again (which starts a new claim window and invalidates the old token).
 */
#define EDIT_HOLD_MS 5000
#define EDIT_IDLE_S  (10 * 60)
#define EDIT_CLAIM_S 60

#define EDIT_TOKEN_LEN 32 /* hex characters, without the terminating NUL */

void edit_mode_init(void);   /* call once at boot, before the key processor and the web server */

void edit_mode_enter(void);  /* encoder button held EDIT_HOLD_MS: opens a new claim window */

/* true while a claim window is open (button held, no browser has claimed the session yet) */
bool edit_mode_claimable(void);
/* claims the session; token receives EDIT_TOKEN_LEN + 1 chars. False if there is nothing to claim. */
bool edit_mode_claim(char *token, size_t len);

/* true if token names the live session; touch = user activity, restarts the idle timer.
 * remaining_s (optional) receives the seconds left until the idle timeout. */
bool edit_mode_check(const char *token, bool touch, int *remaining_s);

/* Logout: ends the session if token names it */
bool edit_mode_exit(const char *token);
