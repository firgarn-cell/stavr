from __future__ import annotations

from dataclasses import dataclass, field
from enum import Enum, auto


class LineState(Enum):
    IDLE = auto()
    RUNNING = auto()
    WAIT_OUT = auto()
    FAULT = auto()


@dataclass
class ConveyorState:
    running: bool = False
    speed_rpm: int = 0
    pulse_count: int = 0
    emergency_stop: bool = False


@dataclass
class SensorState:
    triggered: bool = False
    raw_adc: int = 120
    trigger_count: int = 0


@dataclass
class ActuatorState:
    extended: bool = False
    fault: bool = False
    cycle_count: int = 0


@dataclass
class LineSnapshot:
    conveyor: ConveyorState = field(default_factory=ConveyorState)
    sensor_in: SensorState = field(default_factory=SensorState)
    sensor_out: SensorState = field(default_factory=SensorState)
    actuator: ActuatorState = field(default_factory=ActuatorState)
    parts_processed: int = 0
    fault_events: int = 0
    fsm: LineState = LineState.IDLE
