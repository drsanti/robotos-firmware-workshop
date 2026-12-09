# Workshop Tools

- `flash_preview.py`: Cross-platform preview firmware flasher. Validates `manifest.json` and SHA-256 digests before invoking `esptool`, preserves NVS by default, and supports interactive board/port selection.
  - Verify only: `python tools/flash_preview.py --board ws28p --verify-only`
  - Flash: `python tools/flash_preview.py --board ws28p --port COM17`
- `host_event_monitor.py`: Cross-platform host subscriber/commander for Projects `19-publish-subscribe` and `20-ai-event-telemetry` (decodes COBS + CRC-16/XMODEM frames and can send a harmless `0x80` toggle command).
  - Run: `python tools/host_event_monitor.py --port COM17`
  - With periodic toggle command: `python tools/host_event_monitor.py --port COM17 --toggle-every 3`
