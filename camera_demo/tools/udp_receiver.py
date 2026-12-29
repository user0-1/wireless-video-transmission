#!/usr/bin/env python3
"""PC-side MJP1/UDP receiver. Python is used only for host verification, not firmware."""

import argparse
import time
import zlib
from collections import OrderedDict
from pathlib import Path
import struct

HEADER = struct.Struct(">4sBBHHHHHIIIIQII")
MAX_PAYLOAD = 1400
MAX_FRAGMENTS = 1024
MAX_FRAME_LENGTH = MAX_PAYLOAD * MAX_FRAGMENTS


def parse_packet(packet):
    if len(packet) < HEADER.size:
        raise ValueError("truncated header")
    fields = HEADER.unpack(packet[:HEADER.size])
    (magic, version, packet_type, flags, header_length, index, count,
     payload_length, frame_id, session_id, config_version, frame_length,
     timestamp_us, offset, expected_crc) = fields
    if magic != b"MJP1" or version != 1 or packet_type != 1 or header_length != 48:
        raise ValueError("bad magic/version/type/header length")
    if not 1 <= payload_length <= MAX_PAYLOAD or len(packet) != 48 + payload_length:
        raise ValueError("bad datagram length")
    payload = packet[48:]
    actual_crc = zlib.crc32(packet[:44] + payload) & 0xFFFFFFFF
    if actual_crc != expected_crc:
        raise ValueError("CRC mismatch")
    if not 1 <= count <= MAX_FRAGMENTS or index >= count or not 0 < frame_length <= MAX_FRAME_LENGTH:
        raise ValueError("bad fragment count/index/frame length")
    if (frame_length + MAX_PAYLOAD - 1) // MAX_PAYLOAD != count:
        raise ValueError("frame length/count mismatch")
    if offset != index * MAX_PAYLOAD or offset + payload_length > frame_length:
        raise ValueError("bad payload offset")
    expected_length = MAX_PAYLOAD if index < count - 1 else frame_length - offset
    if payload_length != expected_length:
        raise ValueError("non-final/last fragment length mismatch")
    expected_flags = (1 if index == 0 else 0) | (2 if index == count - 1 else 0)
    if flags != expected_flags:
        raise ValueError("bad flags")
    return {
        "key": (session_id, frame_id, config_version),
        "index": index,
        "count": count,
        "frame_length": frame_length,
        "timestamp_us": timestamp_us,
        "offset": offset,
        "payload": payload,
    }


class Reassembler:
    def __init__(self, max_frames=2, timeout_seconds=0.050):
        self.max_frames = max_frames
        self.timeout_seconds = timeout_seconds
        self.frames = OrderedDict()

    def add(self, fragment, now=None):
        now = time.monotonic() if now is None else now
        for key in [key for key, value in self.frames.items()
                    if now - value["first_seen"] > self.timeout_seconds]:
            del self.frames[key]

        key = fragment["key"]
        if key not in self.frames:
            while len(self.frames) >= self.max_frames:
                self.frames.popitem(last=False)
            self.frames[key] = {
                "data": bytearray(fragment["frame_length"]),
                "seen": bytearray(fragment["count"]),
                "count": fragment["count"],
                "timestamp_us": fragment["timestamp_us"],
                "first_seen": now,
                "remaining": fragment["count"],
            }
        entry = self.frames[key]
        if (entry["count"] != fragment["count"] or
                entry["timestamp_us"] != fragment["timestamp_us"] or
                len(entry["data"]) != fragment["frame_length"]):
            del self.frames[key]
            raise ValueError("inconsistent fragment metadata")

        index = fragment["index"]
        if entry["seen"][index]:
            return None
        start = fragment["offset"]
        entry["data"][start:start + len(fragment["payload"])] = fragment["payload"]
        entry["seen"][index] = 1
        entry["remaining"] -= 1
        self.frames.move_to_end(key)
        if entry["remaining"] == 0:
            del self.frames[key]
            return bytes(entry["data"])
        return None


def make_test_packets(jpeg, session_id=1, frame_id=1, config_version=1, timestamp_us=123456):
    count = (len(jpeg) + MAX_PAYLOAD - 1) // MAX_PAYLOAD
    packets = []
    for index in range(count):
        offset = index * MAX_PAYLOAD
        payload = jpeg[offset:offset + MAX_PAYLOAD]
        flags = (1 if index == 0 else 0) | (2 if index == count - 1 else 0)
        values = [b"MJP1", 1, 1, flags, 48, index, count, len(payload),
                  frame_id, session_id, config_version, len(jpeg), timestamp_us, offset, 0]
        header = bytearray(HEADER.pack(*values))
        crc = zlib.crc32(header[:44] + payload) & 0xFFFFFFFF
        struct.pack_into(">I", header, 44, crc)
        packets.append(bytes(header) + payload)
    return packets


def self_test():
    jpeg = b"\xff\xd8" + bytes(range(256)) * 12 + b"\xff\xd9"
    packets = make_test_packets(jpeg)
    receiver = Reassembler(timeout_seconds=10)
    complete = None
    for packet in reversed(packets):
        complete = receiver.add(parse_packet(packet), now=1.0) or complete
    assert complete == jpeg, "out-of-order reassembly failed"
    corrupted = bytearray(packets[0])
    corrupted[-1] ^= 1
    try:
        parse_packet(bytes(corrupted))
    except ValueError as error:
        assert "CRC" in str(error)
    else:
        raise AssertionError("CRC corruption was not detected")
    print(f"SELF_TEST_OK packets={len(packets)} bytes={len(jpeg)} crc32=0xCBF43926-check-via-zlib")


def main():
    parser = argparse.ArgumentParser(description="Receive and reconstruct MJP1 JPEG frames")
    parser.add_argument("--bind", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=5000)
    parser.add_argument("--output", type=Path, default=Path("received_frames"))
    parser.add_argument("--save-all", action="store_true")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return

    import socket
    args.output.mkdir(parents=True, exist_ok=True)
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((args.bind, args.port))
    receiver = Reassembler()
    completed = 0
    rejected = 0
    print(f"Listening on udp://{args.bind}:{args.port}; output={args.output.resolve()}")
    try:
        while True:
            packet, peer = sock.recvfrom(65535)
            try:
                fragment = parse_packet(packet)
                jpeg = receiver.add(fragment)
            except ValueError as error:
                rejected += 1
                print(f"Rejected packet from {peer}: {error}")
                continue
            if jpeg is None:
                continue
            if not (jpeg.startswith(b"\xff\xd8") and jpeg.endswith(b"\xff\xd9")):
                rejected += 1
                print("Rejected reconstructed frame: JPEG SOI/EOI missing")
                continue
            completed += 1
            (args.output / "latest.jpg").write_bytes(jpeg)
            if args.save_all:
                session_id, frame_id, _ = fragment["key"]
                (args.output / f"{session_id:08x}_{frame_id:08x}.jpg").write_bytes(jpeg)
            print(f"frame={completed} bytes={len(jpeg)} fragments={fragment['count']} rejected={rejected}")
    except KeyboardInterrupt:
        print(f"Stopped: completed={completed}, rejected={rejected}")


if __name__ == "__main__":
    main()
