#!/usr/bin/env python3
"""Linux SocketCAN and simulation web monitor for the STM32N6 terminal."""

from __future__ import annotations

import argparse
import dataclasses
import json
import math
import socket
import struct
import threading
import time
from collections import deque
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from typing import Optional

from protocol import CAN_ID_ALARM_RESET, CAN_ID_STATUS, Status, decode_status, encode_status

CAN_FRAME = struct.Struct("=IB3x8s")


class Store:
    def __init__(self) -> None:
        self.lock = threading.Lock()
        self.started = time.time()
        self.latest: Optional[Status] = None
        self.frames = 0
        self.events: deque[dict] = deque(maxlen=50)
        self.history: deque[dict] = deque(maxlen=120)

    def update(self, status: Status) -> None:
        now = int(time.time() * 1000)
        with self.lock:
            previous = self.latest
            self.latest = status
            self.frames += 1
            self.history.append(
                {"timestamp_ms": now, "temperature_c": status.temperature_c,
                 "confidence": status.confidence_percent}
            )
            if previous is None or previous.state != status.state:
                self.events.appendleft(
                    {"timestamp_ms": now, "message": f"state changed to {status.state}",
                     "alarm": status.state in {"WARNING", "EMERGENCY", "DEGRADED"}}
                )

    def snapshot(self) -> dict:
        with self.lock:
            return {
                "uptime_s": int(time.time() - self.started),
                "frames": self.frames,
                "latest": dataclasses.asdict(self.latest) if self.latest else None,
                "events": list(self.events),
                "history": list(self.history),
            }


class Source:
    def run(self, store: Store) -> None:
        raise NotImplementedError

    def reset_alarm(self) -> None:
        raise NotImplementedError


class SimulationSource(Source):
    def __init__(self) -> None:
        self.reset_requested = False

    def run(self, store: Store) -> None:
        tick = 0
        while True:
            phase = (tick // 20) % 4
            person = phase >= 1
            seat = phase >= 2
            state = ["NORMAL", "WARNING", "EMERGENCY", "EMERGENCY"][phase]
            if self.reset_requested and phase == 3:
                state = "PARK_CHECK"
                person = seat = False
                self.reset_requested = False
            store.update(
                decode_status(
                    encode_status(
                        Status(
                            state, seat, person, 86 if person else 8,
                            int(30 + 8 * math.sin(tick / 10)), 120, 3,
                            False, True, True,
                        )
                    )
                )
            )
            tick += 1
            time.sleep(0.5)

    def reset_alarm(self) -> None:
        self.reset_requested = True


class SocketCanSource(Source):
    def __init__(self, channel: str) -> None:
        self.sock = socket.socket(socket.AF_CAN, socket.SOCK_RAW, socket.CAN_RAW)
        self.sock.bind((channel,))

    def run(self, store: Store) -> None:
        while True:
            can_id, length, payload = CAN_FRAME.unpack(self.sock.recv(CAN_FRAME.size))
            if (can_id & 0x1FFFFFFF) == CAN_ID_STATUS:
                store.update(decode_status(payload[:length]))

    def reset_alarm(self) -> None:
        self.sock.send(CAN_FRAME.pack(CAN_ID_ALARM_RESET, 1, b"\x01".ljust(8, b"\x00")))


INDEX = """<!doctype html><html lang="zh-CN"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>校车安全终端</title>
<style>
:root{--red:#d23948;--ink:#17212b;--muted:#718096;--bg:#eef2f5}
*{box-sizing:border-box}body{margin:0;background:var(--bg);font-family:system-ui,sans-serif;color:var(--ink)}
header{background:#111b25;color:#fff;padding:18px 5vw;display:flex;justify-content:space-between}
main{max-width:1180px;margin:28px auto;padding:0 18px}.hero,.card{background:#fff;border-radius:14px;padding:22px;box-shadow:0 8px 28px #1d2a3514}
.hero{display:flex;justify-content:space-between;align-items:center}.state{font-size:32px;font-weight:900;color:var(--red)}
.grid{display:grid;grid-template-columns:repeat(4,1fr);gap:14px;margin:18px 0}.metric strong{display:block;font-size:28px;margin-top:8px}
.metric span,.sub{color:var(--muted);font-size:12px}.layout{display:grid;grid-template-columns:2fr 1fr;gap:16px}
.sensors{display:grid;grid-template-columns:repeat(2,1fr);gap:12px}.sensor{background:#f5f7f9;border-radius:10px;padding:15px}
.event{padding:10px 0;border-bottom:1px solid #eee;font-size:13px}.alarm{color:var(--red);font-weight:700}
button{border:0;background:var(--red);color:#fff;padding:11px 18px;border-radius:8px;cursor:pointer}
@media(max-width:800px){.grid,.layout{grid-template-columns:1fr 1fr}.layout{grid-template-columns:1fr}}
</style></head><body><header><strong>STM32N6 校车乘员安全终端</strong><span id="clock"></span></header>
<main><section class="hero"><div><span class="sub">LINUX SOCKETCAN MONITOR</span><h1>车辆安全状态</h1></div><div><div id="state" class="state">OFFLINE</div><button onclick="resetAlarm()">报警复位</button></div></section>
<section class="grid"><article class="card metric"><span>CAN 报文</span><strong id="frames">0</strong></article><article class="card metric"><span>AI 置信度</span><strong id="confidence">0%</strong></article><article class="card metric"><span>车内温度</span><strong id="temperature">--</strong></article><article class="card metric"><span>运行时间</span><strong id="uptime">0s</strong></article></section>
<section class="layout"><article class="card"><h2>实时输入</h2><div id="sensors" class="sensors"></div></article><article class="card"><h2>事件</h2><div id="events"></div></article></section></main>
<script>
const yes=x=>x?"是":"否";async function refresh(){let d=await(await fetch("/api/status")).json(),s=d.latest;
document.querySelector("#frames").textContent=d.frames;document.querySelector("#uptime").textContent=d.uptime_s+"s";if(!s)return;
document.querySelector("#state").textContent=s.state;document.querySelector("#confidence").textContent=s.confidence_percent+"%";document.querySelector("#temperature").textContent=s.temperature_c+" C";
let a=[["座椅有人",yes(s.seat_occupied)],["AI 检测人员",yes(s.person_detected)],["车辆停止",yes(s.vehicle_stopped)],["点火开启",yes(s.ignition_on)],["距离",s.distance_cm+" cm"],["倾角",s.tilt_deg+" deg"]];
document.querySelector("#sensors").innerHTML=a.map(x=>`<div class="sensor"><span class="sub">${x[0]}</span><strong>${x[1]}</strong></div>`).join("");
document.querySelector("#events").innerHTML=d.events.map(x=>`<div class="event ${x.alarm?"alarm":""}">${x.message}</div>`).join("")}
async function resetAlarm(){await fetch("/api/reset",{method:"POST"})}setInterval(refresh,1000);setInterval(()=>clock.textContent=new Date().toLocaleTimeString(),1000);refresh();
</script></body></html>"""


def make_handler(store: Store, source: Source):
    class Handler(BaseHTTPRequestHandler):
        def send(self, code: int, content_type: str, body: bytes) -> None:
            self.send_response(code)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self) -> None:
            if self.path == "/":
                self.send(200, "text/html; charset=utf-8", INDEX.encode())
            elif self.path == "/api/status":
                self.send(200, "application/json", json.dumps(store.snapshot()).encode())
            else:
                self.send(404, "text/plain", b"not found")

        def do_POST(self) -> None:
            if self.path == "/api/reset":
                source.reset_alarm()
                self.send(204, "text/plain", b"")
            else:
                self.send(404, "text/plain", b"not found")

        def log_message(self, fmt: str, *args) -> None:
            return

    return Handler


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", choices=["simulation", "socketcan"], default="simulation")
    parser.add_argument("--channel", default="can0")
    parser.add_argument("--listen", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8088)
    args = parser.parse_args()

    store = Store()
    source: Source = SimulationSource() if args.source == "simulation" else SocketCanSource(args.channel)
    threading.Thread(target=source.run, args=(store,), daemon=True).start()
    print(f"monitor running at http://{args.listen}:{args.port} ({args.source})")
    ThreadingHTTPServer((args.listen, args.port), make_handler(store, source)).serve_forever()


if __name__ == "__main__":
    main()
