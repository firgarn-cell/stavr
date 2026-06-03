from __future__ import annotations

from copy import deepcopy

from .models import ActuatorState, ConveyorState, LineSnapshot, LineState, SensorState
from .modbus import ModbusSlave


class ProductionLineSystem:
    """Подсистема VPLD: драйверы + автомат линии + Modbus."""

    def __init__(self) -> None:
        self.conveyor = ConveyorState()
        self.sensor_in = SensorState()
        self.sensor_out = SensorState()
        self.actuator = ActuatorState()
        self.parts_processed = 0
        self.fault_events = 0
        self.fsm = LineState.IDLE
        self._actuator_hold_ms = 0
        self.modbus = ModbusSlave()

    def snapshot(self) -> LineSnapshot:
        return LineSnapshot(
            conveyor=deepcopy(self.conveyor),
            sensor_in=deepcopy(self.sensor_in),
            sensor_out=deepcopy(self.sensor_out),
            actuator=deepcopy(self.actuator),
            parts_processed=self.parts_processed,
            fault_events=self.fault_events,
            fsm=self.fsm,
        )

    def _sync_modbus(self) -> None:
        self.modbus.sync(self.snapshot())

    def set_speed(self, rpm: int) -> None:
        self.conveyor.speed_rpm = max(0, min(3000, int(rpm)))

    def start_conveyor(self) -> str | None:
        if self.conveyor.emergency_stop:
            return "Аварийный останов активен"
        if self.conveyor.speed_rpm == 0:
            self.conveyor.speed_rpm = 600
        self.conveyor.running = True
        self.fsm = LineState.RUNNING
        self._sync_modbus()
        return None

    def stop_conveyor(self) -> None:
        self.conveyor.running = False
        self.fsm = LineState.IDLE
        self.actuator.extended = False
        self._sync_modbus()

    def emergency_stop(self) -> None:
        self.conveyor.running = False
        self.conveyor.emergency_stop = True
        self.fsm = LineState.FAULT
        self.fault_events += 1
        self.actuator.extended = False
        self._sync_modbus()

    def reset_estop(self) -> None:
        self.conveyor.emergency_stop = False
        self.fsm = LineState.IDLE
        self._sync_modbus()

    def reset_counters(self) -> None:
        self.parts_processed = 0
        self.fault_events = 0
        self._sync_modbus()

    def set_sensor(self, which: str, triggered: bool) -> None:
        sensor = self.sensor_in if which == "in" else self.sensor_out
        if triggered and not sensor.triggered:
            sensor.trigger_count += 1
        sensor.triggered = triggered
        sensor.raw_adc = 3800 if triggered else 120
        self._sync_modbus()

    def actuator_extend(self) -> str | None:
        if self.actuator.fault:
            return "Неисправность привода"
        self.actuator.extended = True
        self.actuator.cycle_count += 1
        self._sync_modbus()
        return None

    def actuator_retract(self) -> None:
        self.actuator.extended = False
        self._sync_modbus()

    def tick(self, dt_ms: int) -> None:
        if self.conveyor.running and self.conveyor.speed_rpm > 0:
            pulses = max(1, self.conveyor.speed_rpm * dt_ms // 60000)
            self.conveyor.pulse_count += pulses

        in_trig = self.sensor_in.triggered
        out_trig = self.sensor_out.triggered

        if self.fsm == LineState.RUNNING:
            if in_trig and not self.actuator.extended:
                self.actuator_extend()
                self._actuator_hold_ms = 0
                self.fsm = LineState.WAIT_OUT
        elif self.fsm == LineState.WAIT_OUT:
            self._actuator_hold_ms += dt_ms
            if out_trig:
                self.parts_processed += 1
                self.actuator_retract()
                self.fsm = LineState.RUNNING
            elif self._actuator_hold_ms > 5000:
                self.fault_events += 1
                self.emergency_stop()

        self._sync_modbus()

    def auto_cycle_step(self) -> list[str]:
        """Симуляция прохождения одной детали (как в консольном демо)."""
        log: list[str] = []
        self.set_sensor("in", True)
        log.append("Датчик IN: сработал")
        for _ in range(15):
            self.tick(50)
        self.set_sensor("in", False)
        for _ in range(20):
            self.tick(50)
        self.set_sensor("out", True)
        log.append("Датчик OUT: сработал")
        for _ in range(10):
            self.tick(50)
        self.set_sensor("out", False)
        for _ in range(5):
            self.tick(50)
        log.append(f"Обработано деталей: {self.parts_processed}")
        return log
