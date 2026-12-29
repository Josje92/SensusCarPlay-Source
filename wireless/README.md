# Sensus Wireless — diagnostics 0.2.0

A standalone, experimental IHU 3.2 application derived from SensusCarPlay-Source. It deliberately does not implement wireless CarPlay yet.

**Do not install or run while driving.** Unofficial head-unit software can cause failures. The project is not affiliated with Volvo or Apple.

## Install

In Homebrew, add `Josje92/SensusCarPlay-Source`. The catalog is deliberately excluded from automatic discovery. Install **Sensus Wireless 0.2.0** only if package ID `0x000000F6` is not used by another app on your car. This ID differs from CarPlay Full (0xDB) and upstream SensusCarPlay (0xE9), but there is no global registry of all apps.

## Collect a report

1. Park, unplug your iPhone, close CarPlay Full and turn the car hotspot off in the regular Sensus settings.
2. Open Sensus Wireless, tap the tile for full screen, and capture baseline.
3. Enable the Volvo hotspot using normal Sensus settings, keep the same internet source, and connect your iPhone or Mac to the hotspot. Return to this app and capture with hotspot.
4. Tap **Show report QR** (scroll down if needed). Photograph the QR or scan it, and share the JSON or photo. If both measurements do not fit or scanning fails, use the separate Baseline and Hotspot buttons. USB export remains optional. Review reports before sharing.
5. Turn the hotspot back to your preferred original setting and close the app. Remove via Homebrew if desired.

Snapshots call only local read APIs, classify IPv4 addresses without printing full addresses, record adapter and route counts, route classes, default routes and IP statistics. The known hotspot subnet is a hypothesis from upstream and may differ on your car. This does not demonstrate connectivity, perform discovery, authenticate, capture phone traffic, scan the network or alter any vehicle network configuration. No autostart, receiver, Bluetooth process, firmware flashing, audio or DIM hooks are included. The app writes its own local diagnostic log and copies it to USB only on request.

## Build and validate

```sh
python -m pip install -r requirements.txt
python wireless/build.py
c++ -Wall -Wextra -fsanitize=address,undefined wireless/test.cpp -o /tmp/wireless-test
ASAN_OPTIONS=detect_leaks=0 /tmp/wireless-test
```

Package output: `out/wireless/package`. Use the upstream SPAppstore-SampleRepo repo-tool to create/validate a Homebrew catalog. The published package is built from this folder, and the original upstream application (including its app.conf, build.py and source) is unchanged.

Tested: ARM PE build, IHU loader/ISA checks, portable address parser/classifier and BMP/report tests, exact QR decoding against generated JSON, desktop Qt QML load and state transitions (including the generated BMP), Homebrew repo-tool validation. Not yet tested on an actual IHU or under Qt 5.1. Runtime recovery is not guaranteed. Stop if Sensus hangs or vehicle functions behave unexpectedly.

Upstream credits and license notices are preserved in the package. Changes are under the applicable upstream licenses. No proprietary Volvo files are included.

## QR report schema v2

Generated offline in the app's own data folder. Nothing is transmitted by the app. Each snapshot holds the last capture of its stage in this app session.

- `err`: adapter API, route API, IP statistics API return codes (0 = success).
- `counts`: adapter count, private adapters, internal adapters, route count, default routes, known hotspot routes, interface count, received packets, outbound no-route packets.
- `adapters`: rows of address class, masked prefix (upper 24 bits), prefix length (255 = unknown), gateway class, masked gateway prefix.
- `routes`: rows of destination class, masked prefix, prefix length, gateway class, masked gateway prefix, interface index, metric, route type. Maximum 32 route rows and 8 adapters, with total counts separately reported.
- Address classes: 0 any/default, 1 known hotspot, 2 internal, 3 private, 4 local/multicast, 5 other, 6 unknown. Only private/internal addresses have the upper 24 bits included.

QR implementation: Project Nayuki's QR Code generator (MIT); source and license in `wireless/qr`. The app uses a local BMP and no network access to produce the code. No new vehicle settings are altered.
