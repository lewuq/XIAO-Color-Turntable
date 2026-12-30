"""Read-only, simultaneous serial health check. Requires pyserial."""
import argparse
import contextlib
import re
import statistics
import time

import serial


def open_port(name):
    port = serial.Serial(port=None, baudrate=115200, timeout=0.1)
    port.port = name
    port.dtr = port.rts = False
    port.open()
    return port


def collect(ports, duration):
    start = next_request = time.monotonic()
    samples = {p.port: [] for p in ports}
    while time.monotonic() - start < duration:
        if time.monotonic() >= next_request:
            for port in ports:
                port.write(b"STATUS\n")
            next_request = time.monotonic() + 15
        for port in ports:
            if not port.in_waiting:
                continue
            line = port.readline().decode(errors="replace")
            if " link=" in line:
                fields = re.findall(r"(\w+)=(-?\d+)", line)
                samples[port.port].append({k: int(v) for k, v in fields})
        time.sleep(.01)
    return samples


def report(name, rows):
    if not rows:
        print(name, "no samples")
        return False
    offline = sum(row.get("link") != 1 for row in rows)
    print(name, len(rows), "samples,", offline, "offline")
    healthy = not offline
    for field in ("drops", "txerr", "uartbad", "err", "ioerr", "blocks", "frame"):
        values = [row[field] for row in rows if field in row]
        if len(values) < 2:
            continue
        change = values[-1] - values[0]
        print(" ", field, "delta", change)
        if field in ("blocks", "frame"):
            healthy &= change > 0
        else:
            healthy &= change == 0
    times = sorted(r["rtt"] for r in rows if "rtt" in r)
    if times:
        print("  RTT ms p50/p95/max", statistics.median(times),
              times[int(len(times)*.95)], max(times))
    print("  last", rows[-1])
    return healthy


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--step", default="COM10")
    parser.add_argument("--audio", default="COM19")
    parser.add_argument("--seconds", type=int, default=30)
    args = parser.parse_args()
    if args.seconds < 3:
        parser.error("Use at least three seconds")
    with contextlib.ExitStack() as stack:
        ports = [stack.enter_context(open_port(n)) for n in (args.step, args.audio)]
        result = collect(ports, args.seconds)
    ok = [report(name, rows) for name, rows in result.items()]
    raise SystemExit(0 if all(ok) else 1)
