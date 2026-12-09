#!/usr/bin/env python3
"""Host subscriber & command tool for ROBOTOS Workshop Projects 19 and 20.

Decodes COBS + CRC-16/XMODEM wire frames from rb_transport_serial_t:
  - 0x00: RSP_MSG_LOG (framed debug log text)
  - 0x01: RSP_MSG_HEARTBEAT
  - 0x61: Project 19 sensor telemetry packet
  - 0x70: Project 20 canonical typed AI event packet ('RBAE')
Also prints plain-text console lines and optionally sends a harmless toggle
command (msg_type 0x80) to demonstrate bidirectional pub/sub.
"""

from __future__ import annotations

import argparse
import struct
import sys
import time


def crc16_xmodem(data: bytes) -> int:
    crc = 0
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if (crc & 0x8000) else (crc << 1) & 0xFFFF
    return crc


def cobs_decode(src: bytes) -> bytes | None:
    out = bytearray()
    i = 0
    n = len(src)
    while i < n:
        code = src[i]
        if code == 0 or i + code > n + 1:
            return None
        i += 1
        out.extend(src[i : i + code - 1])
        i += code - 1
        if code < 0xFF and i < n:
            out.append(0)
    return bytes(out)


def cobs_encode(src: bytes) -> bytes:
    out = bytearray()
    code_idx = 0
    out.append(1)
    code = 1
    for b in src:
        if b == 0:
            out[code_idx] = code
            code_idx = len(out)
            out.append(1)
            code = 1
        else:
            out.append(b)
            code += 1
            if code == 0xFF:
                out[code_idx] = code
                code_idx = len(out)
                out.append(1)
                code = 1
    out[code_idx] = code
    return bytes(out)


def build_frame(msg_type: int, seq: int, payload: bytes) -> bytes:
    body = struct.pack("<BHH", msg_type & 0xFF, seq & 0xFFFF, len(payload)) + payload
    crc = crc16_xmodem(body)
    return b"\x00" + cobs_encode(body + struct.pack("<H", crc)) + b"\x00"


def decode_frame(raw: bytes) -> tuple[int, int, bytes] | None:
    dec = cobs_decode(raw)
    if not dec or len(dec) < 7:
        return None
    msg_type, seq, length = struct.unpack_from("<BHH", dec, 0)
    if len(dec) != 5 + length + 2:
        return None
    body = dec[: 5 + length]
    crc_rx, = struct.unpack_from("<H", dec, 5 + length)
    if crc16_xmodem(body) != crc_rx:
        return None
    return msg_type, seq, dec[5 : 5 + length]


def _pb_fields(buf: bytes) -> dict[int, list]:
    out: dict[int, list] = {}
    i = 0
    n = len(buf)
    while i < n:
        tag = 0
        shift = 0
        while i < n:
            b = buf[i]
            i += 1
            tag |= (b & 0x7F) << shift
            if not (b & 0x80):
                break
            shift += 7
        fnum = tag >> 3
        wt = tag & 0x7
        if wt == 0:
            v = 0
            s = 0
            while i < n:
                b = buf[i]
                i += 1
                v |= (b & 0x7F) << s
                if not (b & 0x80):
                    break
                s += 7
            out.setdefault(fnum, []).append(v)
        elif wt == 2:
            ln = 0
            s = 0
            while i < n:
                b = buf[i]
                i += 1
                ln |= (b & 0x7F) << s
                if not (b & 0x80):
                    break
                s += 7
            out.setdefault(fnum, []).append(buf[i : i + ln])
            i += ln
        elif wt == 5:
            out.setdefault(fnum, []).append(buf[i : i + 4])
            i += 4
        elif wt == 1:
            out.setdefault(fnum, []).append(buf[i : i + 8])
            i += 8
        else:
            break
    return out


def format_packet(msg_type: int, seq: int, payload: bytes) -> str:
    if msg_type == 0x00:
        return f"[LOG seq={seq}] {payload.decode('utf-8', 'replace').rstrip()}"
    if msg_type == 0x01:
        return f"[HEARTBEAT seq={seq}] len={len(payload)}"
    if msg_type == 0x2E:
        env = _pb_fields(payload)
        schema = env.get(3, [b""])[-1].decode("utf-8", "replace")
        pub = env.get(4, [b""])[-1].decode("utf-8", "replace")
        inner = _pb_fields(env.get(7, [b""])[-1])
        if schema == "robotos.ai.v1.ClassificationEvent" and inner:
            mod = {1: "IMU", 2: "KWS"}.get(inner.get(4, [0])[-1], str(inner.get(4, [0])[-1]))
            kind = {0: "RESULT", 1: "ENTER", 2: "EXIT", 3: "RECOGNITION", 4: "STATUS"}.get(
                inner.get(5, [0])[-1], str(inner.get(5, [0])[-1])
            )
            cname = inner.get(11, [b"?"])[-1].decode("utf-8", "replace")
            idx = inner.get(6, [0])[-1]
            score_raw = inner.get(12, [b"\x00\x00\x00\x00"])[-1]
            score = struct.unpack("<f", score_raw)[0] if len(score_raw) == 4 else 0.0
            infer_us = inner.get(13, [0])[-1]
            return (
                f"[AI_EVENT seq={seq} pub={pub}] mod={mod} kind={kind} "
                f"class={cname} idx={idx} score={score:.3f} infer={infer_us}us"
            )
    if msg_type == 0x70 and len(payload) == 36:
        magic, tensor_idx, kind, modality, _res, score, infer_us, cname = struct.unpack("<IBBBBfI24s", payload)
        if magic == 0x45414252:  # 'RBAE'
            name = cname.split(b"\x00", 1)[0].decode("utf-8", "replace")
            kind_str = {0: "RESULT", 1: "ENTER", 2: "EXIT", 3: "RECOGNITION", 4: "STATUS"}.get(kind, str(kind))
            mod_str = {1: "IMU", 2: "KWS"}.get(modality, str(modality))
            return f"[AI_EVENT seq={seq}] mod={mod_str} kind={kind_str} class={name} idx={tensor_idx} score={score:.3f} infer={infer_us}us"
    if msg_type == 0x61 and len(payload) == 20:
        magic, uptime_ms, temp_c, free_heap, btn_count = struct.unpack("<IIfII", payload)
        if magic == 0x54425231:  # '1RBT'
            return f"[TELEMETRY seq={seq}] uptime={uptime_ms}ms val={temp_c:.2f} heap={free_heap} btn={btn_count}"
    return f"[FRAME type=0x{msg_type:02x} seq={seq} len={len(payload)}] {payload.hex()}"


def main() -> int:
    parser = argparse.ArgumentParser(description="ROBOTOS Workshop Host Event Monitor (COBS + CRC16)")
    parser.add_argument("--port", required=True, help="Serial port (e.g. COM17, /dev/ttyACM0)")
    parser.add_argument("--baud", type=int, default=115200, help="Baud rate (default: 115200)")
    parser.add_argument("--duration", type=float, default=0.0, help="Optional seconds to run (0 = until Ctrl+C)")
    parser.add_argument("--toggle-every", type=float, default=0.0, help="Optional seconds between harmless 0x80 LED toggle commands")
    args = parser.parse_args()

    try:
        import serial  # type: ignore
    except ImportError:
        print("ERROR: pyserial is required. Install with: pip install pyserial", file=sys.stderr)
        return 1

    ser = serial.Serial(args.port, args.baud, timeout=0.05, write_timeout=0.5)
    buf = bytearray()
    start = time.monotonic()
    last_cmd = start
    seq = 1
    cmd_state = 1
    print(f"Listening on {args.port} @ {args.baud} baud (Ctrl+C to stop)...")
    try:
        while True:
            now = time.monotonic()
            if args.duration > 0 and (now - start) >= args.duration:
                break
            if args.toggle_every > 0 and (now - last_cmd) >= args.toggle_every:
                ser.write(build_frame(0x80, seq, bytes([cmd_state])))
                print(f"[HOST->MCU] Sent LED toggle cmd seq={seq} val={cmd_state}")
                cmd_state ^= 1
                seq += 1
                last_cmd = now
            chunk = ser.read(256)
            if not chunk:
                continue
            for b in chunk:
                if b == 0:
                    if buf:
                        parsed = decode_frame(bytes(buf))
                        if parsed:
                            print(format_packet(*parsed))
                        else:
                            text = bytes(buf).decode("utf-8", "replace").strip()
                            if text:
                                print(text)
                        buf.clear()
                else:
                    buf.append(b)
    except KeyboardInterrupt:
        pass
    finally:
        ser.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
