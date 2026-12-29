# Sensus Wireless — diagnostics 0.3.0

Experimental independent diagnostics for Volvo IHU 3.2. Park before use; third-party software can cause head-unit failures. This is not a wireless CarPlay receiver. Existing CarPlay apps, vehicle network settings, Bluetooth configuration, firewall, DIM and audio are not modified.

## One test session

1. In Homebrew refresh `Josje92/SensusCarPlay-Source` and update Sensus Wireless (package 0xF6). Earlier versions remain in the catalog. Close CarPlay Full and unplug the phone.
2. Use the iPhone's Bluetooth internet as car internet through regular Sensus settings, keep the Volvo hotspot active and connect an iPad to it.
3. Open Sensus Wireless, choose Run connectivity tests, and Start test. In the iPad's Safari, enter the exact `http://...:18765/` shown on the IHU. It should show `SENSUS WIRELESS OK!`. Use the URL even if Safari reports no internet. No port scanning.
4. Optionally connect a Mac to the same Volvo hotspot. Get its assigned IPv4 address in Wi-Fi settings. Download `mac-test.py` from this folder, and run `python3 mac-test.py 192.168.55.X` (replace X with the Mac's actual assigned address, not the gateway). The Mac server listens on that IP only, port 18765, for up to 180 seconds; Ctrl+C stops it. While the IHU test is running, choose the Mac's final IP octet and press Test. HTTP OK means the IHU could initiate a separate TCP and HTTP session. A Mac firewall prompt may appear; use only the ordinary local permission for this temporary Python test or skip it. The device must be on the actual hotspot, no cellular fallback/VPN.
5. Stop & save test (or wait for automatic stop after 120 seconds). Show test QR. Photograph the QR. You can repeat the run in different internet-source configurations; the QR keeps the most recent eight completed results in the current app process. The previous baseline/hotspot QR is also available on the main screen. No USB needed.

Only one RFC1918 private adapter is selected (gateway preferred); the test never binds the internal 198.18.x network, all addresses, or a CarPlay port. Test data is a fixed text reply; no files or device secrets are served. On leaving the full app or timeout the sockets are closed. No auto-start or firewall bypass. A failed test can reflect either firewall, routing or client behavior. TCP table observations are sampled and not packet capture. No actual CarPlay service, mDNS or iAP2 negotiation is attempted in this version. All QR addresses are masked; the test address is shown locally only. Logs omit addresses, Wi-Fi names and passwords.

## Offline reports

Original v2 baseline/hotspot route snapshots remain unchanged. v3 result QR: `tests` holds rows of `[stage, socket_error, adapter_prefix24, routes, hotspot_routes, default_routes, accepted, http_replies_sent, last_peer_class, peak_syn_received, peak_established, reverse_status, reverse_error, elapsed_seconds, tcp_table_ok]`. Stage 3=timeout, 4=setup/runtime error, 5=manual/visibility stop. Setup codes 1=missing ws2.dll, 2=missing export, 3=no RFC1918 adapter; otherwise WinSock error. Reverse status 0=not run, 1=connecting, 2=connected, 3=waiting for HTTP, 4=expected reply, 5=socket error, 6=timeout, 7=unexpected/missing reply. Peer classes as in v2 (1=known hotspot, 3=private). A sent HTTP reply does not alone guarantee browser reception: confirm Safari text. `tcp_table_ok=0` means SYN and established counts are unavailable, not zero observed packets.

## Build

`python wireless/build.py` produces `out/wireless/package`. The diagnostic package is independent from upstream receiver. ARM cross-build, loader/ISA checks, portable parser and QR roundtrip, desktop Qt load and Homebrew validation are performed. Actual WinCE networking has not yet been tested on the vehicle. Upstream license and attribution preserved.
