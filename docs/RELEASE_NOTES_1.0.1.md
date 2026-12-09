# MacroPad 3 firmware 1.0.1

Changes since 1.0.0.

## Highlights

### New way to unlock the settings page: hold the knob for 5 seconds

The 4-key code check is gone. You no longer type a random key sequence to open the web UI. To make changes now:

1. Open the settings page (`http://macropad.local` or the device's IP address).
2. **Hold the knob (encoder button) down for 5 seconds.** At 1.5 s the light starts blinking fast for profile selection. Keep holding: at 5 s profile selection is cancelled and the light **flashes white 3 times**.
3. The open page switches to edit mode by itself. The header shows **Editing** and the time left.

Edit mode ends after **10 minutes without activity**, when you click **Logout** (formerly *Lock*), when you hold the knob again, or when the macropad restarts.

Your normal keys keep working the whole time. In 1.0.0 they were taken over while the code check was waiting.

### The settings page hides everything until you unlock it

Without edit mode the page shows no profiles, settings or status, only how to unlock it. Your configuration can't be read from the network unless someone has physical access to the knob.

## Security changes

- **The session belongs to one browser.** Holding the knob opens a 60-second window. The first browser that claims the session within it gets it, and every other client gets `403`. Open the page *before* you hold the knob so that your browser claims it straight away.
- **Settings and status are protected too.** In 1.0.0 only changes needed a session. Now `GET /api/config`, the Wi-Fi scan and the full `/api/status` do as well.
- **Cross-site request protection.** Every request that needs the session, plus `/api/claim` and `/api/logout`, must carry the `X-MacroPad` header. The session cookie is `HttpOnly` and `SameSite=Strict`.
- Holding the knob again ends the current session. Its token stops working and a new claim window opens.
- Stored Wi-Fi passwords are never sent back to the browser.

The web UI still uses plain HTTP. Click **Logout** when you are done, and don't store passwords as *Type text* macros.

## Status light

| Pattern | 1.0.0 | 1.0.1 |
|---|---|---|
| White double flash, repeating | Waiting for the code keys | (removed) |
| 3 white flashes | (none) | Edit mode turned on |

## Breaking changes for API users

If you call the REST API directly:

- **Removed:** `GET /api/session`, `POST /api/auth/start`, `GET /api/auth/status`, `POST /api/auth/cancel`.
- **Added:** `POST /api/claim`. It takes the edit session during the claim window and sets the `mp_session` cookie.
- `GET /api/status` no longer needs a session. Without one it returns only `{"edit":false,"claim":bool}`. With a session it returns the full status plus `edit` and `edit_ttl` (seconds left).
- Protected routes answer `403` if the session or the `X-MacroPad` header is missing.

The README's *Web API* section has the full route table.

## Documentation and tooling

- The README and user manual describe the new edit-mode flow.
- Flashing instructions: download the release `.zip`, unzip it and use the ESP Web Tool with the addresses in `flash-addresses.txt`.
- `.vscode/settings.json` uses a Windows-style ESP-IDF path.

## Upgrading

Flash 1.0.1 over the air (*Status & maintenance → Firmware update*) or with the ESP Web Tool. Profiles, settings, Wi-Fi networks and Bluetooth pairings are kept. After the update, use the 5-second knob hold instead of the code keys.
