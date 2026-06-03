"""
VPLD — графический пульт управления производственной линией.
"""
from __future__ import annotations

import json
import sys
import tkinter as tk
from datetime import datetime
from pathlib import Path
from tkinter import filedialog, messagebox

import customtkinter as ctk

# корень python/ в sys.path
_ROOT = Path(__file__).resolve().parents[1]
if str(_ROOT) not in sys.path:
    sys.path.insert(0, str(_ROOT))

from vpld.models import LineState
from vpld.system import ProductionLineSystem

ctk.set_appearance_mode("dark")
ctk.set_default_color_theme("blue")

FSM_LABELS = {
    LineState.IDLE: "ОЖИДАНИЕ",
    LineState.RUNNING: "РАБОТА",
    LineState.WAIT_OUT: "ОЖИДАНИЕ OUT",
    LineState.FAULT: "АВАРИЯ",
}


class VpldApp(ctk.CTk):
    def __init__(self) -> None:
        super().__init__()
        self.title("VPLD — Пульт управления производственной линией")
        self.geometry("1100x720")
        self.minsize(960, 640)

        self.plc = ProductionLineSystem()
        self._tick_job: str | None = None
        self._auto_running = False

        self._build_ui()
        self._log("Подсистема инициализирована.")
        self._refresh_ui()
        self._start_tick()

        self.protocol("WM_DELETE_WINDOW", self._on_close)

    def _build_ui(self) -> None:
        self.grid_columnconfigure(1, weight=1)
        self.grid_rowconfigure(0, weight=1)

        # --- Левая панель: управление ---
        left = ctk.CTkFrame(self, width=280)
        left.grid(row=0, column=0, rowspan=2, sticky="nsew", padx=(10, 5), pady=10)
        left.grid_propagate(False)

        ctk.CTkLabel(left, text="Управление", font=ctk.CTkFont(size=18, weight="bold")).pack(
            pady=(12, 8)
        )

        btn_row = ctk.CTkFrame(left, fg_color="transparent")
        btn_row.pack(fill="x", padx=12, pady=4)
        ctk.CTkButton(btn_row, text="Старт", command=self._on_start, fg_color="#2d6a4f").pack(
            side="left", expand=True, fill="x", padx=2
        )
        ctk.CTkButton(btn_row, text="Стоп", command=self._on_stop, fg_color="#555").pack(
            side="left", expand=True, fill="x", padx=2
        )

        ctk.CTkButton(
            left, text="АВАРИЙНЫЙ СТОП", command=self._on_estop, fg_color="#9b2226", hover_color="#bb3e03"
        ).pack(fill="x", padx=12, pady=6)

        ctk.CTkButton(left, text="Сброс E-STOP", command=self._on_reset_estop).pack(
            fill="x", padx=12, pady=2
        )
        ctk.CTkButton(left, text="Сброс счётчиков", command=self._on_reset_counters).pack(
            fill="x", padx=12, pady=2
        )

        ctk.CTkLabel(left, text="Скорость конвейера (RPM)").pack(anchor="w", padx=14, pady=(12, 0))
        self.speed_var = tk.IntVar(value=900)
        self.speed_slider = ctk.CTkSlider(
            left, from_=0, to=3000, number_of_steps=60, command=self._on_speed_slide
        )
        self.speed_slider.set(900)
        self.speed_slider.pack(fill="x", padx=12, pady=4)
        self.speed_label = ctk.CTkLabel(left, text="900 RPM")
        self.speed_label.pack()

        ctk.CTkLabel(left, text="Исполнительный механизм", font=ctk.CTkFont(weight="bold")).pack(
            pady=(14, 4)
        )
        act_row = ctk.CTkFrame(left, fg_color="transparent")
        act_row.pack(fill="x", padx=12)
        ctk.CTkButton(act_row, text="Выдвинуть", command=self._on_extend).pack(
            side="left", expand=True, fill="x", padx=2
        )
        ctk.CTkButton(act_row, text="Втянуть", command=self._on_retract).pack(
            side="left", expand=True, fill="x", padx=2
        )

        ctk.CTkLabel(left, text="Эмуляция датчиков", font=ctk.CTkFont(weight="bold")).pack(pady=(14, 4))
        self.sensor_in_var = tk.BooleanVar()
        self.sensor_out_var = tk.BooleanVar()
        ctk.CTkSwitch(
            left, text="Датчик IN", variable=self.sensor_in_var, command=self._on_sensor_toggle
        ).pack(anchor="w", padx=14, pady=2)
        ctk.CTkSwitch(
            left, text="Датчик OUT", variable=self.sensor_out_var, command=self._on_sensor_toggle
        ).pack(anchor="w", padx=14, pady=2)

        ctk.CTkButton(left, text="Авто-цикл детали", command=self._on_auto_cycle).pack(
            fill="x", padx=12, pady=(12, 4)
        )
        ctk.CTkButton(left, text="Экспорт состояния JSON", command=self._on_export).pack(
            fill="x", padx=12, pady=4
        )

        # --- Центр: состояние ---
        center = ctk.CTkFrame(self)
        center.grid(row=0, column=1, sticky="nsew", padx=5, pady=10)
        center.grid_columnconfigure((0, 1), weight=1)
        center.grid_rowconfigure((0, 1, 2), weight=1)

        self.card_fsm = self._make_card(center, "Автомат линии", 0, 0, colspan=2)
        self.lbl_fsm = ctk.CTkLabel(self.card_fsm, text="—", font=ctk.CTkFont(size=22, weight="bold"))
        self.lbl_fsm.pack(pady=8)

        self.card_conv, self.lbl_conv = self._make_card_with_label(center, "Конвейер", 1, 0)
        self.card_sin, self.lbl_sin = self._make_card_with_label(center, "Датчик IN", 1, 1)
        self.card_sout, self.lbl_sout = self._make_card_with_label(center, "Датчик OUT", 2, 0)
        self.card_act, self.lbl_act = self._make_card_with_label(center, "Привод", 2, 1)

        stats = ctk.CTkFrame(center)
        stats.grid(row=3, column=0, columnspan=2, sticky="ew", padx=8, pady=8)
        self.lbl_stats = ctk.CTkLabel(stats, text="", justify="left")
        self.lbl_stats.pack(padx=12, pady=8)

        # --- Правая панель: Modbus ---
        right = ctk.CTkFrame(self, width=300)
        right.grid(row=0, column=2, sticky="nsew", padx=(5, 10), pady=10)
        right.grid_propagate(False)

        ctk.CTkLabel(right, text="Modbus RTU", font=ctk.CTkFont(size=18, weight="bold")).pack(
            pady=(12, 8)
        )

        self.reg_box = ctk.CTkTextbox(right, height=140, font=ctk.CTkFont(family="Consolas", size=12))
        self.reg_box.pack(fill="x", padx=10, pady=4)

        ctk.CTkButton(right, text="Запрос 0x03 (5 рег.)", command=self._on_modbus_read).pack(
            fill="x", padx=10, pady=6
        )

        ctk.CTkLabel(right, text="Кадр запроса (HEX)").pack(anchor="w", padx=12)
        self.hex_req = ctk.CTkEntry(right, font=ctk.CTkFont(family="Consolas"))
        self.hex_req.pack(fill="x", padx=10, pady=2)

        ctk.CTkLabel(right, text="Кадр ответа (HEX)").pack(anchor="w", padx=12, pady=(6, 0))
        self.hex_resp = ctk.CTkEntry(right, font=ctk.CTkFont(family="Consolas"))
        self.hex_resp.pack(fill="x", padx=10, pady=2)

        ctk.CTkLabel(
            right,
            text="Рег.0 — RPM\nРег.1 — флаги\nРег.2–3 — детали\nРег.4 — аварии",
            justify="left",
            text_color="gray70",
        ).pack(anchor="w", padx=12, pady=8)

        # --- Лог ---
        log_frame = ctk.CTkFrame(self)
        log_frame.grid(row=1, column=1, columnspan=2, sticky="nsew", padx=(5, 10), pady=(0, 10))
        log_frame.grid_columnconfigure(0, weight=1)
        log_frame.grid_rowconfigure(1, weight=1)

        ctk.CTkLabel(log_frame, text="Журнал событий", font=ctk.CTkFont(weight="bold")).grid(
            row=0, column=0, sticky="w", padx=10, pady=(8, 0)
        )
        ctk.CTkButton(log_frame, text="Очистить", width=80, command=self._clear_log).grid(
            row=0, column=1, sticky="e", padx=10, pady=(8, 0)
        )

        self.log_box = ctk.CTkTextbox(log_frame, height=120, font=ctk.CTkFont(family="Consolas", size=12))
        self.log_box.grid(row=1, column=0, columnspan=2, sticky="nsew", padx=10, pady=8)

    def _make_card(self, parent, title: str, row: int, col: int, colspan: int = 1):
        f = ctk.CTkFrame(parent)
        f.grid(row=row, column=col, columnspan=colspan, sticky="nsew", padx=8, pady=8)
        ctk.CTkLabel(f, text=title, font=ctk.CTkFont(weight="bold")).pack(pady=(8, 0))
        return f

    def _make_card_with_label(self, parent, title: str, row: int, col: int):
        f = self._make_card(parent, title, row, col)
        lbl = ctk.CTkLabel(f, text="—", justify="left")
        lbl.pack(padx=12, pady=12)
        return f, lbl

    def _log(self, msg: str) -> None:
        ts = datetime.now().strftime("%H:%M:%S")
        self.log_box.insert("end", f"[{ts}] {msg}\n")
        self.log_box.see("end")

    def _clear_log(self) -> None:
        self.log_box.delete("1.0", "end")

    def _start_tick(self) -> None:
        self.plc.tick(50)
        self._refresh_ui()
        self._tick_job = self.after(50, self._start_tick)

    def _on_close(self) -> None:
        if self._tick_job:
            self.after_cancel(self._tick_job)
        self.destroy()

    def _refresh_ui(self) -> None:
        s = self.plc.snapshot()
        self.lbl_fsm.configure(text=FSM_LABELS.get(s.fsm, "?"))

        conv_txt = (
            f"{'РАБОТА' if s.conveyor.running else 'СТОП'}\n"
            f"{s.conveyor.speed_rpm} RPM\n"
            f"Импульсы: {s.conveyor.pulse_count}\n"
            f"E-STOP: {'ДА' if s.conveyor.emergency_stop else 'нет'}"
        )
        self.lbl_conv.configure(text=conv_txt)

        self.lbl_sin.configure(
            text=f"{'СРАБОТАЛ' if s.sensor_in.triggered else '—'}\n"
            f"ADC: {s.sensor_in.raw_adc}\n"
            f"Срабатываний: {s.sensor_in.trigger_count}"
        )
        self.lbl_sout.configure(
            text=f"{'СРАБОТАЛ' if s.sensor_out.triggered else '—'}\n"
            f"ADC: {s.sensor_out.raw_adc}\n"
            f"Срабатываний: {s.sensor_out.trigger_count}"
        )
        self.lbl_act.configure(
            text=f"{'ВЫДВИНУТ' if s.actuator.extended else 'ВТЯНУТ'}\n"
            f"Циклов: {s.actuator.cycle_count}\n"
            f"Авария: {'ДА' if s.actuator.fault else 'нет'}"
        )

        self.lbl_stats.configure(
            text=f"Обработано деталей: {s.parts_processed}    |    Событий аварий: {s.fault_events}"
        )

        lines = []
        for reg, desc, val in self.plc.modbus.register_map():
            lines.append(f"[{reg:02d}] {val:5d}  {desc}")
        self.reg_box.delete("1.0", "end")
        self.reg_box.insert("1.0", "\n".join(lines))

        self.sensor_in_var.set(s.sensor_in.triggered)
        self.sensor_out_var.set(s.sensor_out.triggered)

    def _on_speed_slide(self, val: float) -> None:
        rpm = int(val)
        self.speed_var.set(rpm)
        self.speed_label.configure(text=f"{rpm} RPM")
        self.plc.set_speed(rpm)

    def _on_start(self) -> None:
        err = self.plc.start_conveyor()
        if err:
            self._log(f"Старт: {err}")
            messagebox.showwarning("Старт", err)
        else:
            self._log("Конвейер запущен")
        self._refresh_ui()

    def _on_stop(self) -> None:
        self.plc.stop_conveyor()
        self._log("Конвейер остановлен")
        self._refresh_ui()

    def _on_estop(self) -> None:
        self.plc.emergency_stop()
        self._log("АВАРИЙНЫЙ ОСТАНОВ")
        self._refresh_ui()

    def _on_reset_estop(self) -> None:
        self.plc.reset_estop()
        self._log("E-STOP сброшен")
        self._refresh_ui()

    def _on_reset_counters(self) -> None:
        self.plc.reset_counters()
        self._log("Счётчики сброшены")
        self._refresh_ui()

    def _on_extend(self) -> None:
        err = self.plc.actuator_extend()
        if err:
            messagebox.showwarning("Привод", err)
        else:
            self._log("Привод выдвинут")
        self._refresh_ui()

    def _on_retract(self) -> None:
        self.plc.actuator_retract()
        self._log("Привод втянут")
        self._refresh_ui()

    def _on_sensor_toggle(self) -> None:
        self.plc.set_sensor("in", self.sensor_in_var.get())
        self.plc.set_sensor("out", self.sensor_out_var.get())
        self._refresh_ui()

    def _on_auto_cycle(self) -> None:
        if not self.plc.conveyor.running:
            self.plc.set_speed(self.speed_var.get())
            self.plc.start_conveyor()
            self._log("Авто-цикл: старт конвейера")
        for line in self.plc.auto_cycle_step():
            self._log(line)
        self._refresh_ui()

    def _on_modbus_read(self) -> None:
        req = self.plc.modbus.build_read_holding(0, 5)
        resp = self.plc.modbus.process_request(req)
        self.hex_req.delete(0, "end")
        self.hex_req.insert(0, req.hex(" ").upper())
        self.hex_resp.delete(0, "end")
        self.hex_resp.insert(0, resp.hex(" ").upper() if resp else "(ошибка)")
        self._log(f"Modbus 0x03: запрос {len(req)} б, ответ {len(resp)} б")
        self._refresh_ui()

    def _on_export(self) -> None:
        s = self.plc.snapshot()
        data = {
            "conveyor": s.conveyor.__dict__,
            "sensor_in": s.sensor_in.__dict__,
            "sensor_out": s.sensor_out.__dict__,
            "actuator": s.actuator.__dict__,
            "parts_processed": s.parts_processed,
            "fault_events": s.fault_events,
            "fsm": s.fsm.name,
            "modbus_holding": self.plc.modbus.holding[:8],
        }
        path = filedialog.asksaveasfilename(
            defaultextension=".json",
            filetypes=[("JSON", "*.json")],
            initialfile="vpld_state.json",
        )
        if path:
            Path(path).write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
            self._log(f"Экспорт: {path}")


def main() -> None:
    app = VpldApp()
    app.mainloop()


if __name__ == "__main__":
    main()
