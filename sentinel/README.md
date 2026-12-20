# MeshCore Sentinel 0.1

Experimental Public flood monitor for ESP32 and nRF52 repeaters, based on Dutch-MeshCore/dmc-dev at 26f5c08. No Pi or external service. No change to private messages. Normal forwarding, ACL, allow-list and earlier filter checks still apply.

## Test first

Run `bash sentinel/test.sh` from the repository root. Optional local replay with `bash sentinel/test.sh /absolute/path/to/export.csv` uses timestamp, packet_hash and text. Keep exports private. This feeds the actual plaintext parser and detector and assumes each row is Public flood traffic. It cannot simulate the radio, routing, authentication, ACL or other filters. `probe.cpp` measures standalone object size only.

PlatformIO targets for initial verification are `pio run -e heltec_v4_repeater` and `pio run -e Heltec_t114_repeater`. Review your variant, radio settings and access configuration before installation. No prebuilt release.

## CLI

Check `filter` and `filter sentinel stats` first. The DMC master filter must be enabled for Sentinel to see packets. Review existing settings before using `filter on` because it also activates existing DMC rules. On a test board, `filter dryrun on` simulates drops across **all** DMC filter rules. Do not change global dry-run on a live repeater without reviewing the effect on existing policies.

- `filter sentinel monitor` counts only. Default on boot.
- `filter sentinel stats` shows mode, master switch, dry-run and cumulative counters.
- `filter sentinel protect` requests drops for campaign or echo matches. Master dry-run still takes precedence. Test locally first.
- `filter sentinel off` bypasses Sentinel. `filter sentinel clear` forgets observations and counters without switching mode.

All Sentinel state is in RAM. Reboot restores monitor mode and clears observations. No automatic escalation or permanent block list. The five compiled name stems survive reboot.

## Reading the counters

Names counts an exact case-insensitive ASCII stem (DeBaron, VluggeJapie, ClownBassie, Adriaan, Robin) with 1–6 digits. Campaign also requires a context word in both messages and a changed number for the same stem within 24 hours of its last contextual match. Repeat7d counts the same transition within seven days, including 24-hour matches. These are overlapping counters, not identities. The five profiles use local receipt time. Clock changes can affect windows.

Echo compares the exact sender and body after removing trailing ASCII spaces. Both must gain the same positive number of spaces within 1800 seconds. A 64-bit non-cryptographic fingerprint, receipt time and padding lengths occupy 16 bytes per entry. The oldest entry is replaced after 256 ESP or 128 nRF observations. High traffic shortens effective retention. A false match is possible. No claimed hop counts are used. Short greetings, names and quotes may be legitimate. Validate before enforcement.

## Test log

Every nonzero Sentinel signal produces a serial CSV line at 115200 baud:
`SENTINEL,time,packet_hash,decision,signals`. The time is the repeater's RTC
Unix time; the hash is the standard 8-byte MeshCore packet hash, not a node ID.
`candidate` records a weak signal; `would_block` is a campaign/echo match in
monitor or global dry-run; `blocked` means Sentinel rejected forwarding in
protect mode with dry-run disabled. Other relay rules may independently reject
packets. No private traffic, public message plaintext, or claimed hops are logged.

On ESP32 only the same events are appended to a separate file capped at 64 KiB.
The first events are retained until the cap, then only serial events continue.
Use USB serial `sentinel log erase` before a new test and `sentinel log` to dump
the stored events at the end. Use PuTTY session logging to save the CSV lines
on your computer; there is no need to leave a computer connected during an ESP
test. The file survives resets, but detector state does not. On nRF52 use serial
capture instead. Sentinel's counters remain available with `filter sentinel stats`.
