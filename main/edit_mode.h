#pragma once
#include <stdbool.h>

/*
 * Web UI access mode (device wide).
 *
 * The web UI is always readable. Changing anything needs edit mode, which only physical access
 * grants: hold the encoder button for EDIT_HOLD_MS. Edit mode ends after EDIT_IDLE_S without user
 * activity in the web UI, when the page's Logout button is pressed, or on reboot.
 */
#define EDIT_HOLD_MS 5000
#define EDIT_IDLE_S  (10 * 60)

void edit_mode_init(void);   /* call once at boot, before the key processor and the web server */

void edit_mode_enter(void);  /* encoder button held EDIT_HOLD_MS (also restarts the idle timer) */
void edit_mode_exit(void);   /* Logout */
/* true while edit mode is on; remaining_s (optional) receives the seconds left until the idle timeout */
bool edit_mode_active(int *remaining_s);
/* user activity in the web UI: restarts the idle timer. Returns false (and does nothing) in read-only mode. */
bool edit_mode_touch(void);
