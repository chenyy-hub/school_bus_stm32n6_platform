"""CAN protocol shared by the Linux monitor."""

from __future__ import annotations

import dataclasses
import struct

CAN_ID_ALARM_RESET = 0x102
CAN_ID_STATUS = 0x201

STATE_NAMES = {
    0: "NORMAL",
    1: "PARK_CHECK",
    2: "WARNING",
    3: "EMERGENCY",
    4: "DEGRADED",
    5: "UPDATE",
}


@dataclasses.dataclass
class Status:
    state: str
    seat_occupied: bool
    person_detected: bool
    confidence_percent: int
    temperature_c: int
    distance_cm: int
    tilt_deg: int
    ignition_on: bool
    vehicle_stopped: bool
    vehicle_input_valid: bool


def decode_status(data: bytes) -> Status:
    if len(data) < 8:
        raise ValueError("status frame must contain 8 bytes")
    state, seat, person, confidence, temp_raw, distance, tilt, vehicle = data[:8]
    temperature = struct.unpack("b", bytes([temp_raw]))[0]
    return Status(
        state=STATE_NAMES.get(state, f"UNKNOWN_{state}"),
        seat_occupied=bool(seat),
        person_detected=bool(person),
        confidence_percent=confidence,
        temperature_c=temperature,
        distance_cm=distance,
        tilt_deg=tilt,
        ignition_on=bool(vehicle & 0x01),
        vehicle_stopped=bool(vehicle & 0x02),
        vehicle_input_valid=bool(vehicle & 0x04),
    )


def encode_status(status: Status) -> bytes:
    state_id = next((key for key, value in STATE_NAMES.items() if value == status.state), 0)
    vehicle = (
        int(status.ignition_on)
        | (int(status.vehicle_stopped) << 1)
        | (int(status.vehicle_input_valid) << 2)
    )
    return bytes(
        [
            state_id,
            int(status.seat_occupied),
            int(status.person_detected),
            status.confidence_percent,
            status.temperature_c & 0xFF,
            status.distance_cm,
            status.tilt_deg,
            vehicle,
        ]
    )

