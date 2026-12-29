# Sensus Wireless — prototype 0.5.0

Experimental independent diagnostics for Volvo IHU 3.2. Park before use; third-party software can cause head-unit failures. The optional prototype attempts an actual wireless CarPlay handshake without rendering or playing sound. Earlier diagnostic views remain available. No firewall, internet-source, factory CarPlay, DIM or audio changes.

## Wireless CarPlay test (new in 0.5.0)

Refresh the existing Homebrew repository and install 0.5.0. Park, unplug the iPhone, close CarPlay Full and leave Bluetooth and Wi-Fi on. Choose **Wireless CarPlay test** and:

1. With Bluetooth internet sharing disabled in Sensus, start A. Unlock the iPhone and accept a CarPlay pairing request if shown.
2. Wait up to three minutes or stop manually. If necessary, manually enable Bluetooth internet as the car's internet source, then return and start B. The two buttons label the intended conditions, not verified vehicle settings.
3. Stop and show the wireless test QR. It retains up to four completed runs in this app process. Photograph it. Restore the original hotspot and internet settings afterward; the app may have turned on the hotspot through the upstream known AP-setting command.

This prototype uses the upstream iAP2/Bluetooth service, vehicle authentication chip, pairing and RTSP receiver. It requests a hotspot only once if reported off, and advertises/listens only on a detected private IPv4 interface. No separate AP driver was demonstrated. It reports Bonjour discovery but does not actively invite a detected phone over HTTP. If there is no private interface, no listener is opened; the firewall is not altered, so the session may still be blocked. No display output, no audio output, no process patches, no autostart, no firmware changes. A successfully negotiated session does not mean usable wireless CarPlay yet. Pairing identities are stored in the app's own data directory. Stop before driving; if stopping fails, restart Sensus while parked.

The v5 QR contains up to four rows in `runs`, ordered as in `experiment::Result` in prototype_status.h. It exports counters/error codes, not credentials, phone identities or full IP addresses. The experiments have a 180-second limit, five-second UI heartbeat lease and ten-second stop grace. Both helpers share upstream receiver exclusion locks. The ARM build is validated, but the prototype has not been tested on actual vehicle hardware.


## Wi-Fi capability survey (new in 0.4.0)

Park and close CarPlay Full. Refresh the existing Homebrew repository and install the new version. Open **Wi-Fi capability survey** and tap **Read capabilities** once. The inventory reads metadata from a fixed list of files in `\Windows` and classifies non-secret driver descriptor names in `HKLM\Drivers\Active` and subkey names in `HKLM\Comm`. It checks exports of already loaded modules and readable PE32 export tables against a fixed allowlist. It does not load vendor DLLs, query undocumented commands, call setters, open device handles, or copy firmware. Only aggregate counts and known API flags are saved in the QR. A Windows CE ROM module may lack a readable PE representation; absent or partial results do not prove lack of support.

Optionally use the three capture buttons, after selecting the matching settings manually (only if available): hotspot off / Bluetooth internet off; hotspot on / Bluetooth internet off (iPad connected); hotspot on / Bluetooth internet on (same iPad connected, iPhone as source). Return to the app after each. The app does not set or verify these modes; the labels record the user's intended setup. Existing observations already cover the latter two; skip repeated work if desired. Tap **Show Wi-Fi report QR**. No USB or Mac needed. Restore the original network settings afterward.

### v4 schema

`hw` may be null if the inventory has not completed. `hw.files` uses the ordering in `hardware.h` (15 fixed names); each row is `[disk_state, disk_export_mask, scanned_names, total_names, current_process_loaded_state, loaded_export_mask]`. Disk state: 0 not visible (file/path not found), 1 inaccessible/other error, 2 unreadable or unsupported PE representation, 3 complete PE export scan, 4 partial scan (max 2048 names, bounded reads). Loaded state: 0 API unavailable, 1 not present in this process, 2 present. Export bits use the zero-based order of the 26 exact names in `hardware.h`; presence alone is not proof of working hardware. No attempt is made to load missing drivers or call their exports.

`hw.drivers` and `hw.comm`: `[registry_error, entry_count, truncated, wifi_hint_count, bluetooth_hint_count, ethernet_hint_count, ndis_hint_count, virtual_hint_count, pan_hint_count]`. Hint classes can overlap; registry strings themselves are not exported. Max 128 entries per root. `net` has three rows, each either null or `[adapter_error, route_error, adapters, private_adapters, internal_adapters, routes, defaults, hotspot_routes, interfaces]`. No full addresses, SSIDs, passwords, MACs, device identifiers or firmware binaries in this report.

The observed upstream control path is `Telematics.exe` through `IPILib.dll` (known hotspot status/configuration), not a demonstrated separate AP or direct radio driver. This version does not claim Wi-Fi Direct, hosted network, or direct AP support. See [upstream architecture](../docs/how-it-works.md) and [hotspot implementation](../src/hotspot.h).

## Existing connectivity test (optional)

1. In Homebrew refresh `Josje92/SensusCarPlay-Source` and update Sensus Wireless (package 0xF6). Earlier versions remain in the catalog. Close CarPlay Full and unplug the phone.
2. Use the iPhone's Bluetooth internet as car internet through regular Sensus settings, keep the Volvo hotspot active and connect an iPad to it.
3. Open Sensus Wireless, choose Run connectivity tests, and Start test. In the iPad's Safari, enter the exact `http://...:18765/` shown on the IHU. It should show `SENSUS WIRELESS OK!`. Use the URL even if Safari reports no internet. No port scanning.
4. Optionally connect a Mac to the same Volvo hotspot. Get its assigned IPv4 address in Wi-Fi settings. Download `mac-test.py` from this folder, and run `python3 mac-test.py 192.168.55.X` (replace X with the Mac's actual assigned address, not the gateway). The Mac server listens on that IP only, port 18765, for up to 180 seconds; Ctrl+C stops it. While the IHU test is running, choose the Mac's final IP octet and press Test. HTTP OK means the IHU could initiate a separate TCP and HTTP session. A Mac firewall prompt may appear; use only the ordinary local permission for this temporary Python test or skip it. The device must be on the actual hotspot, no cellular fallback/VPN.
5. Stop & save test (or wait for automatic stop after 120 seconds). Show test QR. Photograph the QR. You can repeat the run in different internet-source configurations; the QR keeps the most recent eight completed results in the current app process. The previous baseline/hotspot QR is also available on the main screen. No USB needed.

Only one RFC1918 private adapter is selected (gateway preferred); the test never binds the internal 198.18.x network, all addresses, or a CarPlay port. Test data is a fixed text reply; no files or device secrets are served. On leaving the full app or timeout the sockets are closed. No auto-start or firewall bypass. A failed test can reflect either firewall, routing or client behavior. TCP table observations are sampled and not packet capture. No actual CarPlay service, mDNS or iAP2 negotiation is attempted in this version. All QR addresses are masked; the test address is shown locally only. Logs omit addresses, Wi-Fi names and passwords.

## Offline reports

Original v2 baseline/hotspot route snapshots remain unchanged. v3 result QR: `tests` holds rows of `[stage, socket_error, adapter_prefix24, routes, hotspot_routes, default_routes, accepted, http_replies_sent, last_peer_class, peak_syn_received, peak_established, reverse_status, reverse_error, elapsed_seconds, tcp_table_ok]`. Stage 3=timeout, 4=setup/runtime error, 5=manual/visibility stop. Setup codes 1=missing ws2.dll, 2=missing export, 3=no RFC1918 adapter; otherwise WinSock error. Reverse status 0=not run, 1=connecting, 2=connected, 3=waiting for HTTP, 4=expected reply, 5=socket error, 6=timeout, 7=unexpected/missing reply. Peer classes as in v2 (1=known hotspot, 3=private). A sent HTTP reply does not alone guarantee browser reception: confirm Safari text. `tcp_table_ok=0` means SYN and established counts are unavailable, not zero observed packets.

## Build

`python wireless/build.py` produces `out/wireless/package`. The diagnostic package is independent from upstream receiver. ARM cross-build, loader/ISA checks, portable PE bounds/name parser, address parser and QR roundtrip, desktop Qt load and Homebrew validation are performed. Actual WinCE networking has not yet been tested on the vehicle. Upstream license and attribution preserved.
