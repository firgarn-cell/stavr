from __future__ import annotations

from .models import LineSnapshot

HOLDING_COUNT = 32
SLAVE_ADDRESS = 1


def crc16_modbus(data: bytes) -> int:
    crc = 0xFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ 0xA001 if (crc & 1) else crc >> 1
    return crc & 0xFFFF


class ModbusSlave:
    def __init__(self) -> None:
        self.holding = [0] * HOLDING_COUNT

    def sync(self, line: LineSnapshot) -> None:
        flags = 0
        if line.conveyor.running:
            flags |= 0x0001
        if line.conveyor.emergency_stop:
            flags |= 0x0002
        if line.sensor_in.triggered:
            flags |= 0x0004
        if line.sensor_out.triggered:
            flags |= 0x0008
        if line.actuator.extended:
            flags |= 0x0010
        self.holding[0] = line.conveyor.speed_rpm
        self.holding[1] = flags
        self.holding[2] = line.parts_processed & 0xFFFF
        self.holding[3] = (line.parts_processed >> 16) & 0xFFFF
        self.holding[4] = line.fault_events

    def register_map(self) -> list[tuple[int, str, int]]:
        return [
            (0, "Скорость конвейера (RPM)", self.holding[0]),
            (1, "Флаги (run/e-stop/IN/OUT/act)", self.holding[1]),
            (2, "Детали (младшие 16 бит)", self.holding[2]),
            (3, "Детали (старшие 16 бит)", self.holding[3]),
            (4, "События аварий", self.holding[4]),
        ]

    def process_request(self, request: bytes) -> bytes:
        if len(request) < 4:
            return b""
        rx_crc = request[-2] | (request[-1] << 8)
        if crc16_modbus(request[:-2]) != rx_crc:
            return b""

        addr, func = request[0], request[1]
        if addr not in (SLAVE_ADDRESS, 0):
            return b""

        if func == 0x03 and len(request) >= 8:
            start = (request[2] << 8) | request[3]
            count = (request[4] << 8) | request[5]
            if start + count > HOLDING_COUNT:
                return self._exception(addr, func, 0x02)
            payload = bytearray([addr, func, count * 2])
            for i in range(count):
                v = self.holding[start + i]
                payload.append((v >> 8) & 0xFF)
                payload.append(v & 0xFF)
            crc = crc16_modbus(payload)
            return bytes(payload) + bytes([crc & 0xFF, crc >> 8])

        if func == 0x06 and len(request) >= 8:
            reg = (request[2] << 8) | request[3]
            value = (request[4] << 8) | request[5]
            if reg >= HOLDING_COUNT:
                return self._exception(addr, func, 0x02)
            self.holding[reg] = value
            crc = crc16_modbus(request[:6])
            return request[:6] + bytes([crc & 0xFF, crc >> 8])

        return self._exception(addr, func, 0x01)

    @staticmethod
    def _exception(addr: int, func: int, code: int) -> bytes:
        payload = bytes([addr, func | 0x80, code])
        crc = crc16_modbus(payload)
        return payload + bytes([crc & 0xFF, crc >> 8])

    def build_read_holding(self, start: int = 0, count: int = 5) -> bytes:
        req = bytearray(
            [
                SLAVE_ADDRESS,
                0x03,
                (start >> 8) & 0xFF,
                start & 0xFF,
                (count >> 8) & 0xFF,
                count & 0xFF,
            ]
        )
        crc = crc16_modbus(req)
        req.append(crc & 0xFF)
        req.append(crc >> 8)
        return bytes(req)
