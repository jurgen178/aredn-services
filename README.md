# AREDN Services for ESP32

An experimental lightweight local web server for the **AREDN (Amateur Radio Emergency Data Network)**. It runs on an Arduino Nano ESP32 and provides a message board, a camera snapshot page, and browser-based radio calculators without requiring external internet or central server infrastructure.

<img src="https://github.com/jurgen178/aredn-services/blob/main/doc/DSC_3293.JPG" alt="AREDN">

<img src="https://github.com/jurgen178/aredn-services/blob/main/doc/msg-board-www.jpg" alt="Message board" width="500">

<img src="https://github.com/jurgen178/aredn-services/blob/main/doc/msg-board-pictures.jpg" alt="Message board" width="500">

## Features

* The browser polls the message board every 30 seconds by default and requests only messages newer than the latest received ID.
* HTTP responses use `Connection: close` to free TCP sockets promptly.
* Messages are stored as validated fixed-size binary records in FFat. JSON is used for import and export.
* Messages support Green, Orange (warning), and Red (emergency) priorities, with browser-side rendering and filtering.
* An optional SPI SD card stores message attachments; the text board works without it.
* The service portal, message board, camera, Radio Tools and Mesh Invaders synchronize the device clock from the visiting browser; the message board also periodically corrects clock drift.
* The camera snapshot is fetched once every 30 seconds by a background task, independently of the number of viewers.
* Radio Tools provides browser-side Maidenhead locator and radio link-budget calculators without additional ESP32 processing.
* Morse Playground encodes, plays and practices Morse code locally in the browser, with sound and screen light.

## System Requirements

* **Hardware:** Arduino Nano ESP32, or an equivalent ESP32 board with sufficient flash memory mapped for FFat.
* **Client:** A modern web browser with HTML5 and ES6 support.

## Hardware

The optional SSD1306 OLED uses the board's default I2C interface and address `0x3C`. When connected, it cycles every five seconds through five screens: main server status, a large two-line IP address, the newest message, SD attachment status, and camera status. The SD screen shows whether a card was detected at startup (otherwise it asks to insert a card and restart), the free and total card size, the attachment file count, their total size, and pending staged parts. Free space is rounded down for display and may be lowered by an additional display step when it would otherwise match the rounded card size. These values are cached and refreshed at most once a minute, and not while an attachment upload, commit, or download is running. The camera screen shows the snapshot age and actual JPEG dimensions, the measured interval between the last two successful snapshots, the next requested resolution, and the duration and bytes received in the last camera fetch (including failed attempts). Until two snapshots have been received, the measured refresh interval is shown as waiting. The main screen shows the router connection state and Wi-Fi signal strength. If no router Wi-Fi credentials are saved, the OLED displays the setup access point name, password, and setup URL. The web service can also run without the OLED.

On the Nano ESP32, the built-in RGB LED independently indicates the age of the latest successful camera snapshot: green through 35 seconds, blue over 35 through 45 seconds, and red thereafter. It turns green when a new image arrives and stays off until the first image is received or when camera settings are cleared. This is the current snapshot age, not the measured refresh interval shown on the OLED. The LED uses the board's active-low `LED_RED`, `LED_GREEN`, and `LED_BLUE` pins (14, 15, and 16 with the default Arduino pin numbering); other boards do not use these pins.

### OLED Wiring

For an Arduino Nano ESP32, connect a 4-pin I2C SSD1306 OLED as follows:

| OLED pin | Nano ESP32 pin | Description |
| --- | --- | --- |
| `VCC` | `3V3` | 3.3 V supply |
| `GND` | `GND` | Ground |
| `SDA` | `A4` / `SDA` | I2C data |
| `SCL` | `A5` / `SCL` | I2C clock |

<img src="https://github.com/jurgen178/aredn-services/blob/main/doc/DSC_3227.JPG" alt="ESP32" width="500">

<img src="https://github.com/jurgen178/aredn-services/blob/main/doc/DSC_3225.JPG" alt="ESP32" width="500">

Check the module's pin labels before connecting it. Do not apply 5 V to a 3.3 V-only OLED module.

## Installation

Choose either the web flasher or build from source.

### Flash with the web flasher

The firmware can be flashed online directly to the board using the [AREDN Firmware Flasher](https://bitfabrik.io/aredn-services-firmware/).

<img src="https://github.com/jurgen178/aredn-services/blob/main/doc/web-flasher.png" alt="Web flasher" width="500">

Connect the board to your computer by USB, open the page in a supported browser, and follow its instructions. After flashing, connect to the `AREDN-Server-Setup` access point and follow the setup steps below.

### Build and flash from source

You can build and install the firmware from the [GitHub source repository](https://github.com/jurgen178/aredn-services):

1. Install the ESP32 board package in the Arduino IDE.
2. Select an Arduino Nano ESP32 or a compatible ESP32 board with FFat support.
3. Install these libraries through the Arduino Library Manager:
   * ESPAsyncWebServer
   * Adafruit GFX Library
   * Adafruit SSD1306
4. Open `aredn-services.ino`, select the correct board and port, then upload the sketch.
5. Connect to the `AREDN-Server-Setup` access point and follow the setup steps below.

The service uses the ESP32's built-in `WiFi`, `Wire`, `FFat`, FreeRTOS, and system libraries. `WebServer` and `ArduinoJson` are not required.

## Setup

The device always starts the `AREDN-Server-Setup` access point, including while connected to router Wi-Fi:

* **Access point:** `AREDN-Server-Setup`
* **Password:** `arednsetup`
* **Setup page:** `http://192.168.4.1/setup`

Connect a phone or computer to the setup access point and open the setup page. The setup pages and configuration APIs are available only through this access point, not through router Wi-Fi or the AREDN network.

### Wi-Fi Setup

<img src="https://github.com/jurgen178/aredn-services/blob/main/doc/wifi-setup.png" alt="Wi-Fi setup" width="500">

Choose Wi-Fi network on the setup page. Scan for nearby networks and select one, or enter the SSID manually for a hidden network; then enter the Wi-Fi password. A current-connection panel near the top shows the router connection status and the router and setup access point IP addresses. The ESP32 tests the connection and saves working credentials in non-volatile storage. The Wi-Fi settings can be changed later through the setup access point.

### Reolink Camera Setup

Open the camera setup page at `http://192.168.4.1/setup/camera` while connected to the setup access point:

1. Give the RLC-510A a reserved IPv4 address on a network reachable by the ESP32.
2. Enable the camera's HTTP port in Reolink settings. The default port is `80`; see Reolink's [port settings guide](https://support.reolink.com/articles/900000621783-How-to-Configure-Reolink-Ports-Settings/).
3. Enter the camera IP, HTTP port, Reolink username, and password.

The password is stored in ESP32 Preferences and is never returned by the setup API or sent to camera-page viewers. The camera-to-ESP32 request uses HTTP and includes the camera credentials in that local request. Use a dedicated camera account and keep the camera connection on a trusted local network; do not expose the camera's HTTP port to the mesh or Internet.

## Services

The service portal is available at `/`. The message board is served at `/msg-board`, with its API under `/msg-board/api/`. The camera snapshot page is available at `/camera`. Radio Tools is available at `/tools`, Morse Playground at `/morse-playground`, and Mesh Invaders at `/mesh-invaders`.

### Morse Playground

Enter text and play it at 5–30 WPM using sound, a flashing screen signal, or both. The **Morse code** section is open by default and can be collapsed for listening practice; its state is saved in the browser. Morse sequences use `·` for a dot and `—` for a dash, distinct from punctuation in the message. The currently transmitted character and its Morse code are highlighted in the existing message and code fields. Editing the message stops playback. Letters A–Z, digits and the punctuation in the reference table are supported; unsupported characters are reported rather than silently omitted. Word boundaries are shown as `/`. Playback stops when the page is hidden. Screen flashes depend on browser timing and are not intended as precision signaling equipment. Each section's light can be switched on or off during playback; disable it if flashing is uncomfortable. Sound applies to all sections; the speed setting controls playback, the paddle keyer and fixed-speed straight-key practice.

For extra time to recognize each character, enable **Longer pauses** and choose 2× to 10× the normal pause (default 3×) before sending a message. Pauses between letters and between words are extended, while dots, dashes and spacing within a letter stay at the selected speed. Changes apply to the next message and the settings are saved in the browser.

Practice recognizing random letters and digits. **Show pattern** optionally displays the Morse sequence and is off by default. To practice sending, choose a character group and **Straight key**: press the on-screen key or Space for a dot or dash. With **Fixed WPM**, a press shorter than two dot lengths at the selected WPM is a dot, otherwise a dash; the page shows the current timing. With **Auto**, start by sending R (`· — ·`); the first recognizable R sets the initial timing. Auto gradually adjusts its approximate WPM and dot/dash threshold from complete attempts as you practice. After three ambiguous errors on the same single-kind pattern, it asks for another R and then returns to the previous target. The estimate excludes thinking time and may be inaccurate during a sudden speed change. The browser remembers the timing mode, but Auto measures again each time the page starts or Auto is selected. Alternatively, choose **Paddle keyer (Iambic A)**: hold the physical key immediately left of X for dots and X for dashes (Y/X on a German keyboard, Z/X on an English keyboard), or hold the on-screen paddles. Hold both to alternate. On touchscreens both paddles can be held at once. With the pointer over a paddle, the left mouse button selects that side and the right button selects the other; hold both to alternate. Browser or OS context-menu behavior can limit right-click use. Focus outside text fields and other controls to use keyboard shortcuts.

In listening practice, after three incorrect guesses the answer remains visible while a four-second countdown runs before the next character plays automatically. Select **New character** to skip the wait.

Speed, sound, light switches, pattern visibility, character group, key type and timing mode are saved in the browser's local storage. They normally survive reloads and browser restarts, but are specific to the browser and page origin and may be cleared or unavailable in private browsing. Messages and practice results are not saved.

After a pause, the sending exercise automatically checks the character. It waits longer for incomplete or incorrect input; straight-key practice also adapts this wait to the operator's spacing within a bounded range. The next character appears after a correct answer; errors keep the same target for another attempt. The last result stays visible while you continue; errors show both the sent and expected patterns. Select a character in the reference table to play its pattern at the selected speed; its dots and dashes are highlighted even when sound is off or unavailable. This is browser-based practice, not a radio transmitter or precision keying device.

The page works without server APIs, external libraries or internet access. For another web server, copy [morse-playground.html](morse-playground.html) as a standalone file; it can also be opened locally in a modern browser. The portal link appears only on the controller's `/morse-playground` HTTP(S) route; the standalone page links to the bitfabrik.io tools overview instead. This file is the source for the identical firmware page. `build.ps1` regenerates `MorsePlaygroundPage.h` before compiling; for other build methods, run `node test\generate-morse-page.js` after editing the HTML. Commit the regenerated header and run `node test\morse-playground-test.js` to check that both copies match.

### Mesh Invaders

Play in a browser using the arrow keys or A/D and Space, or use the on-screen controls. Each press or tap fires one shot; holding fire does not repeat. Destroy the descending formation, avoid enemy fire, and protect yourself behind destructible shields. Use the optional fullscreen button where supported. The game has no audio and runs locally in the browser after the page loads.

Scores are submitted after game over. Player names contain 1–16 ASCII letters, numbers, dots, underscores or hyphens; names are compared without regard to case. The server keeps the best result per name and the top ten players. Because scores are submitted by the browser, they are not cheat-proof and the list is intended for a trusted local network. If submission fails, reconnect and retry before leaving the game-over screen.

The list is stored in ESP32 Preferences/NVS and survives normal reboots and FFat formatting. Use **Mesh Invaders highscores** on the setup access point to export a JSON backup, restore it (replacing the list after confirmation), or clear the list. A full flash erase or erasure of the NVS partition can remove it, so export a backup before controller maintenance.

### Message Board

The board supports message submission, priority filtering, search, and administrative editing and import/export. The export button appears in the administrator controls after sign-in; the messages themselves remain publicly readable through the paginated API. Messages persist in FFat across restarts.

An optional SPI SD card stores attachments separately from the messages. On the Nano ESP32, connect CS to D10, MOSI to D11, MISO to D12, and SCK to D13. Use a module and power supply compatible with 3.3 V signals and a FAT32-formatted card. For a module that supports both 3.3 V and 5 V operation, such as an Adafruit SD module, use the Nano ESP32's 3V3 supply directly, not 5 V. Check the module's documentation for the correct 3.3 V power pin and supply requirements. The firmware does not format the card. Insert it before starting the device; shut down before removing or replacing it. Card status is determined at startup, not continuously.

<img src="https://github.com/jurgen178/aredn-services/blob/main/doc/DSC_3758.JPG" alt="Nano ESP32 with SD card module" width="500">
<img src="https://github.com/jurgen178/aredn-services/blob/main/doc/DSC_3759.JPG" alt="Nano ESP32 with SD card module" width="500">
<img src="https://github.com/jurgen178/aredn-services/blob/main/doc/DSC_3760.JPG" alt="Nano ESP32 with SD card module" width="500">

Without a mounted card, attachment controls are hidden and text messages continue to work. An attachment whose card or file is unavailable is shown as a plain dimmed `📎 name (unavailable)` placeholder. Image loads and file downloads automatically retry temporary storage and connection failures without a page reload. Download links show the transfer progress while the browser receives the file; use **Cancel** to stop the transfer or a pending retry. The browser's download starts after the transfer completes. The server keeps an SD download open across brief lock contention and retries short reads before reporting an unrecoverable transfer failure. Invalid image data is reported as unavailable instead of repeatedly downloaded. With a card, select up to four files per message, each at most 6 MB (6,000,000 bytes). JPEG, PNG, and WebP images can also be placed at the cursor with **Insert image at cursor**; otherwise attachments appear after the text. Only a thumbnail is loaded initially; click it to load and expand the stored image within the message. The original is displayed as the browser loads it; click again to cancel expansion or return to the thumbnail. How progressively the image appears depends on its format and the browser. The expanded image is limited to the message width and can be saved using the browser's image menu where supported. For each selected image, choose either a resized JPEG or the original. Resizing flattens transparency to white and aims for at most 204.8 KB and 1280 pixels on the longest side. The original is retained only when it fits the 6 MB limit. Other files, including other image formats, have download links.

The board stores attachment references as Markdown-like text such as `![map](attachment:0123456789abcdef0123456789abcdef)`. The label supplies the suggested filename when saving an attachment or image; preview images use a `-preview.jpg` suffix. Labels can be edited, and uploaded names are sanitized and limited to 64 characters, so they may differ from the original filename. Images resized during upload use a `.jpg` extension. The references count toward the message's 1024-byte UTF-8 limit. Administrators can add, remove, and reposition attachments while editing a message. The board deletes unreferenced managed files after successful edits, deletions, resets, and imports, and at a normal startup when the message store was loaded intact. Cleanup waits for active attachment downloads to finish. If the internal store needed startup repair, automatic startup cleanup is skipped to avoid deleting potentially recoverable files. Interrupted or abandoned staged uploads are cleaned at startup. Up to 64 staged file parts can be waiting at once; if that limit is reached, remove pending files or restart to clean abandoned uploads.

**The JSON export does not contain attachment files.** It contains the text references only. Back up the SD card's `board-attachments/files` directory separately along with the JSON export; shut down the device before removing the card. Resetting the board or importing a different archive can remove files no longer referenced by the installed messages, so keep a separate SD backup before those operations.

### Camera Snapshot

The Camera Snapshot page shows a still JPEG image, refreshed about every 30 seconds. Beside its age, it shows the megapixels of the displayed image. Its preview can be expanded to fullscreen in supported browsers. The SVG overlay is drawn in each visitor's browser and remains separate from the camera JPEG.

The ESP32 starts with Reolink's `cmd=Snap` JPEG endpoint at the camera's default resolution. A background FreeRTOS task normally starts one snapshot request every 30 seconds, independently of viewer count; download time is part of that interval. When camera-to-ESP32 transfers remain slow, a time-based controller gradually reduces the requested resolution through 896 × 672 and 640 × 480. Before increasing resolution it estimates the next image's transfer time from observed image sizes, throughput, and response time; a quick small image alone does not trigger an upgrade to a much larger one. If the estimate is missing or remains unfavorable, the controller occasionally tries the higher level after at least 15 minutes so that a stale size estimate cannot keep it stuck indefinitely. Individual slow transfers do not cause an immediate change, and connection failures alone do not reduce resolution. The controller starts over at the default resolution when camera settings change or the device restarts.

Connection and transfer timeouts adapt to recent successful transfers within safety limits. Transient failures are retried after 3 seconds, doubling to at most 10 seconds on consecutive failures; a successful update resets the retry delay. If a slow viewer still holds the spare buffer, the update is retried after 5 seconds without discarding the current image. The latest JPEG is held in two bounded PSRAM buffers so the active image can be served while the next one is downloaded. The browser checks the status endpoint every 5 seconds (at most every 30 seconds while an image download is running), downloads the JPEG only when its version changes, and shows the snapshot age reported by the device. Refreshing pauses while the page is hidden.

The resolution controller measures the camera-to-ESP32 transfer, not individual viewers' connections. The camera status API and browser console report the next requested resolution level (0 is default, 1–2 are the sizes above), the last camera fetch duration and byte count, and the next download timeout. The serial console also logs the request level and separate header and download durations. Actual JPEG dimensions depend on the camera's response to the requested size.

The browser retries an interrupted cached-image download even if the status endpoint is temporarily unavailable, using a bounded backoff. It reports received and expected byte counts on failure and uses a progress timeout plus an overall safety limit. For image responses, the server allows a longer TCP acknowledgement timeout than the library default; the serial log reports how many bytes were supplied to the HTTP response, not how many the browser received. Wi-Fi station disconnect events are logged with their reason code, uptime, count, and free heap, including intentional disconnects during Wi-Fi reconfiguration.

Snapshots larger than the 2,097,152-byte buffer limit are rejected and reported in the camera status.

### Radio Tools

The Radio Tools page contains two client-side calculators:

* **Maidenhead Locator** accepts even-length locators from 2 to 12 characters and estimates the distance, initial bearing, and center coordinates between them.
* **Link Budget Calculator** estimates transmit EIRP, free-space path loss, received signal level, and link margin from frequency, distance, transmit power, antenna gains, feedline losses, and receiver sensitivity.

Calculations run in the visitor's browser; the ESP32 only serves the page. Link-budget results are free-space estimates and do not model terrain, obstacles, Fresnel-zone clearance, interference, polarization, or weather.

## Storage and Limits

Messages are stored in `/messages.dat` as fixed-size records with a checksum. Replacement files are written through temporary FFat files so normal imports, edits, and deletions do not modify the active file in place.

The in-memory index supports up to 4096 records. Imports currently retain at most 4095 messages; larger imports are accepted but truncated. JSON fixtures in the project are intended for import and pagination testing.

Supported import fields are `id`, `date` in UTC ISO-8601 format (`YYYY-MM-DDTHH:MM:SSZ`), `name`, `text`, and optional `priority` (`green`, `orange`, or `red`).

## API Reference

### Message Board API

* `GET /msg-board/api/messages` returns newest messages first, at most 100 per request (default 20). Optional parameters: `limit=<n>`, `after=<id>`, `before=<id>`, `search=<term>`, `priority=green|orange|red|all`, `rev=<revision>`, and `boot=<boot-id>`. Clients pass the revision (`r`) and boot ID (`b`) from their previous response as `rev` and `boot`; the response flag `f` is then `true` when a message was edited, deleted, imported, or reset after that revision, or when the device has restarted, and the client must reload the list instead of polling incrementally. It returns `503` with `{"error":"board_busy"}` instead of waiting if a board write currently holds the storage lock; the web UI retries these reads.
* `POST /msg-board/api/messages` submits a message.
* `GET /msg-board/api/messages/export.json` downloads the complete board as JSON; it requires an admin session.
* `GET /msg-board/api/time` returns the current device clock state.
* `POST /msg-board/api/time` sets the device time manually using form field `epoch`; it requires an admin session.
* `GET /msg-board/api/attachments/status` reports `mounted_at_startup` and whether attachment operations are `available`; it does not detect card removal after startup.
* `POST /msg-board/api/attachments/upload?id=<id>&part=data|preview` uploads a raw file part. IDs are 32 lowercase hexadecimal characters; data is limited to 6 MB (6,000,000 bytes) and previews to 32,768 bytes. Only one part is uploaded at a time. Uploads are staged until a message referencing the ID is accepted.
* `GET /msg-board/api/attachments/staged?id=<id>&part=data|preview` returns the staged part's byte count; `DELETE /msg-board/api/attachments/staged?id=<id>` discards staged parts.
* `GET /msg-board/api/attachments/file?id=<id>` downloads an accepted file. Add `preview=1` for the JPEG thumbnail or `image=1` for an inline JPEG, PNG, or WebP image.

Example response from `GET /msg-board/api/messages`:

```json
{"r":2,"b":"a1b2c3d4e5f60718","f":true,"v":true,"s":"client","e":1790968087,"p":[{"i":10,"t":1790939700,"u":"W6AM","m":"Acknowledged."}]}
```

### Administration API

These endpoints require the admin session cookie created by login. Up to four admin sessions can be active at once; each random token expires after one hour, and logout ends only that browser's session. Login is blocked for one minute after five failed attempts:

* `POST /msg-board/api/admin/login` with form field `password`
* `POST /msg-board/api/admin/logout` (admin session required)
* `GET /msg-board/api/admin/status`
* `POST /msg-board/api/admin/import` with an `application/json` file body; the board answers `202` once the upload is stored and finishes the import in a background task
* `GET /msg-board/api/admin/import/status` reports `{"state":"processing"}`, `{"state":"done","count":<n>}`, `{"state":"failed","reason":"<reason>"}`, or `{"state":"idle"}`
* `DELETE /msg-board/api/admin/message?id=<id>` and `POST /msg-board/api/admin/message?id=<id>` with form fields `name`, `text`, and `priority` return `202` while the board edits or deletes the message in a background task. Only one edit/delete runs at a time; a competing request gets `409` with `{"error":"board_busy"}` and its browser waits for the active operation to finish before asking the administrator to retry.
* `GET /msg-board/api/admin/message/mutation/status` reports `{"state":"processing"}`, `{"state":"done"}`, `{"state":"failed"}`, or `{"state":"idle"}`
* `DELETE /msg-board/api/admin/messages`
* `POST /msg-board/api/admin/format/prepare` starts the time-limited confirmation for a full FFat reset
* `POST /msg-board/api/admin/format` erases the whole FFat partition like a new board after the challenge and exact `FORMAT FFAT` confirmation are supplied; the request can take up to two minutes, and this deletes all FFat files but does not delete Preferences data

### Device and Setup APIs

`GET /api/status` returns Wi-Fi, heap, and uptime information, the existing top-level board fields, and a `services` object containing the full status details and volatile page access count for each main service. Status endpoints return indented JSON for easier reading in a browser. Counts include only successful requests for `/msg-board`, `/camera`, `/tools`, and `/mesh-invaders`; API requests and the home page are not counted. Counts reset on restart.

`GET /msg-board/api/status` returns the board readiness, message and storage metrics, and access count. `GET /tools/api/status` returns its status and access count. `GET /camera/api/status` returns the camera snapshot status and access count.

`POST /api/time/sync` accepts a form field `epoch` and submits a browser time sample to the device clock. The root, camera, and message-board pages call it when opened; the message board also calls it during its periodic refresh. Large corrections and corrections after manual time setting require agreement from three distinct clients whose samples are within 10 seconds of each other. Each sample is advanced by the time elapsed since it arrived, a client's newer sample replaces its older one, and samples older than one hour are discarded.

The following setup pages and APIs are only available to clients connected to the `AREDN-Server-Setup` access point:

* `GET /setup` serves the setup selection page.
* `GET /setup/wifi` serves the Wi-Fi configuration page.
* `GET /setup/camera` serves the Reolink camera configuration page.
* `GET /setup/mesh-invaders` serves highscore backup, restore, and clear controls.
* `POST /setup/api/mesh-invaders/scores` replaces the leaderboard using form fields `count` and `name0`/`score0` through `name9`/`score9`, as needed. The entries must be valid, unique by name, and sorted by score descending. An empty list clears the leaderboard.
* `GET /api/wifi/status` returns connection state and setup/router IP addresses.
* `POST /api/wifi/scan` starts an asynchronous scan for nearby networks.
* `GET /api/wifi/networks` returns `scanning`, `complete` with scan results, or `idle`.
* `POST /api/wifi/config` accepts form fields `ssid` and `password`; credentials are saved after a successful connection.
* `GET`, `POST`, and `DELETE /api/camera/config` read, save, and clear camera settings.

### Camera Snapshot API

* `GET /camera/api/status` reports the camera status, snapshot availability, and age without revealing camera settings.
* `GET /camera/image.jpg` serves the current cached JPEG. Before the first successful snapshot, it returns `503`.

### Mesh Invaders API

* `GET /mesh-invaders/api/scores` returns `{"version":1,"scores":[{"name":"PLAYER","score":100}]}`. The setup page exports the same format as JSON.
* `POST /mesh-invaders/api/scores` accepts form fields `name` and `score` (an integer from 0 to 1000000000), and returns the current leaderboard. An existing name is updated only when its new score is higher. Ties retain their existing order.
* `GET /mesh-invaders/api/status` reports the leaderboard storage status and game page access count. The game itself remains playable when leaderboard storage is unavailable.

### Radio Tools

* `GET /tools` serves the browser-based Maidenhead Locator and Link Budget Calculator page. The calculators do not use additional API endpoints.

## Examples

Submit a message:

```powershell
Invoke-WebRequest http://device-address/msg-board/api/messages -Method Post -Body @{
  name = 'W6AM'
  text = 'Acknowledged.'
  priority = 'green'    # 'green' = normal, 'orange' = important, 'red' = urgent
}
```

Read the newest messages:

```powershell
Invoke-RestMethod 'http://device-address/msg-board/api/messages?limit=20'
```

Use `after=<id>` for newer messages and `before=<id>` for older messages. Additional filters are `search=<term>` and `priority=green|orange|red|all`.

## Security and Deployment

The service uses plain HTTP and is intended for a trusted local AREDN network. It does not provide TLS. The firmware no longer requires `arduino_secrets.h`.

## Load Test

`load-test.ps1` runs staged polling and posting tests against a configured device. Set `$BaseUri` at the top of the script before running it:

```powershell
.\load-test.ps1
```

The device clock must already be valid before running the posting stage. The script requires PowerShell and network access to the device.

Attachment tests can run without a card: `node --test test\board-attachments-test.js` exercises the browser logic, including bounded retries for transient SD upload contention. `test\sd-attachment-storage-test.cpp` uses fake SD and SPI objects under `test\sd-stubs`; `test\attachment-references-test.cpp` and `test\attachment-retry-test.cpp` cover reference and retry logic. These simulations do not replace testing the SPI wiring, card, power supply, and transfers on hardware.

To exercise the live board's SD workflow, run `.\test\board-attachment-workflow-test.ps1`. It prompts for the admin password without echoing or saving it, keeps it in memory only until cleanup, uses a board image larger than 2.5 MB, creates 12 temporary image posts by default, adds and removes images through the admin API, verifies stored bytes, and removes only messages and attachments created by that test run. The image posts alternate between two test users. In only the first two uploads, one other user posts a short message while a separate reader fetches the message list; this bounds contention to three active requests (upload, post, read), then waits/retries on a busy response. All other operations run sequentially to keep the workload suitable for the ESP32. If the board restarts during the test, it retries the admin login before cleanup. Use `-BaseUri` or `-PostCount` to adjust the target and the number of posts. Run with `-PreflightOnly` to check board readiness and find a suitable image without changing the board.

## Articles & Write-ups
Check out my blog articles for detailed tutorials and step-by-step guides:

- [AREDN Server for ESP32](https://bitfabrik.io/blog/index.php?id=298)

- [Installing AREDN firmware on a MikroTik SXTsq Antenna](https://bitfabrik.io/blog/index.php?id=299)

- [AREDN Setup for Antenna and Camera on one Ethernet cable](https://bitfabrik.io/blog/index.php?id=300)
