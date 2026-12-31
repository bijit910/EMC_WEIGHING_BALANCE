#!/usr/bin/env python3
"""Find EMC SmartScale balances on this network.

Usage: find_scale.py [broadcast-address]   e.g. 192.168.1.255
       find_scale.py --selftest
"""
import socket
import sys
import threading
import time

PORT = 4210
PROBE = b"EMCSCALE?"
PREFIX = "EMC SmartScale "


def find(target="255.255.255.255", port=PORT, seconds=3.0):
    """Return {ip: mac} for every balance that answers."""
    found = {}
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
        s.settimeout(0.3)
        end = time.monotonic() + seconds
        next_probe = 0.0
        while time.monotonic() < end:
            if time.monotonic() >= next_probe:  # UDP can drop packets, so repeat
                s.sendto(PROBE, (target, port))
                next_probe = time.monotonic() + 1
            try:
                data, (ip, _) = s.recvfrom(128)
            except socket.timeout:
                continue
            text = data.decode(errors="replace")
            if text.startswith(PREFIX):
                mac = text[len(PREFIX):]
                found[ip] = "".join(c for c in mac if c.isprintable())
    return found


def selftest():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as fake:
        fake.bind(("127.0.0.1", 0))

        def reply():
            data, addr = fake.recvfrom(64)
            assert data == PROBE
            fake.sendto(b"junk", addr)
            fake.sendto(b"EMC SmartScale AA:BB", addr)

        threading.Thread(target=reply, daemon=True).start()
        assert find("127.0.0.1", fake.getsockname()[1], 1.0) == {"127.0.0.1": "AA:BB"}
    print("selftest OK")


def main():
    if sys.argv[1:] == ["--selftest"]:
        return selftest()
    found = find(*sys.argv[1:2])
    for ip, mac in found.items():
        print(f"http://{ip}   MAC {mac}")
    if not found:
        sys.exit("No balance found. Check you are on the same network, or pass "
                 "its broadcast address (e.g. 192.168.1.255).")


if __name__ == "__main__":
    main()
