"""Графическая оболочка калькулятора многоразрядных целых чисел."""
from __future__ import annotations

import tkinter as tk
from tkinter import filedialog, messagebox, ttk
from pathlib import Path

from bigint_wrapper import (
    BigIntLibrary, BigIntError, OP_COMPARE, OP_ADD, OP_SUBTRACT,
    OP_MULTIPLY, OP_DIVIDE, OP_SQRT,
)


OPERATIONS = [
    ("Сравнение", OP_COMPARE),
    ("Сложение", OP_ADD),
    ("Вычитание", OP_SUBTRACT),
    ("Умножение", OP_MULTIPLY),
    ("Деление", OP_DIVIDE),
    ("Целый корень", OP_SQRT),
]


class CalculatorApp(tk.Tk):
    def __init__(self, backend: BigIntLibrary | None = None):
        super().__init__()
        self.title("Многоразрядная целочисленная арифметика")
        self.geometry("850x575")
        self.minsize(700, 480)
        self.backend = backend or BigIntLibrary()
        self.number_a = tk.StringVar(value="123456789012345678901234567890")
        self.number_b = tk.StringVar(value="98765432109876543210")
        self.operation_label = tk.StringVar(value="Умножение")
        self.status = tk.StringVar(value="Готово к вычислению")
        self.last_result = ""

        self.configure(bg="#f4f6fa")
        style = ttk.Style(self)
        if "clam" in style.theme_names():
            style.theme_use("clam")
        style.configure("Panel.TFrame", background="#ffffff")
        style.configure("Main.TLabel", font=("DejaVu Sans", 11), background="#ffffff")
        style.configure("Title.TLabel", font=("DejaVu Sans", 17, "bold"), background="#ffffff")
        style.configure("Action.TButton", padding=(14, 8), font=("DejaVu Sans", 11, "bold"))
        style.configure("TCombobox", padding=4)

        outer = tk.Frame(self, bg="#f4f6fa", padx=24, pady=20)
        outer.pack(fill="both", expand=True)
        panel = ttk.Frame(outer, style="Panel.TFrame", padding=24)
        panel.pack(fill="both", expand=True)
        panel.columnconfigure(1, weight=1)
        ttk.Label(panel, text="Калькулятор больших целых чисел", style="Title.TLabel").grid(
            row=0, column=0, columnspan=2, sticky="w", pady=(0, 7))
        ttk.Label(panel, text="Вычислительная библиотека C99 • Интерфейс Python / Tkinter", style="Main.TLabel").grid(
            row=1, column=0, columnspan=2, sticky="w", pady=(0, 25))

        self.first_entry = self._entry(panel, 2, "Первое число", self.number_a)
        self.second_entry = self._entry(panel, 3, "Второе число", self.number_b)
        ttk.Label(panel, text="Операция", style="Main.TLabel").grid(row=4, column=0, sticky="w", pady=(9, 9))
        self.selection = ttk.Combobox(panel, textvariable=self.operation_label,
                                      values=[label for label, _ in OPERATIONS], state="readonly", font=("DejaVu Sans", 11))
        self.selection.grid(row=4, column=1, sticky="ew", pady=(9, 9))
        self.selection.bind("<<ComboboxSelected>>", lambda _event: self._update_fields())

        buttons = ttk.Frame(panel, style="Panel.TFrame")
        buttons.grid(row=5, column=0, columnspan=2, sticky="w", pady=(15, 16))
        ttk.Button(buttons, text="Вычислить", command=self.calculate, style="Action.TButton").pack(side="left", padx=(0, 12))
        ttk.Button(buttons, text="Сохранить результат", command=self.save, style="Action.TButton").pack(side="left")

        ttk.Label(panel, text="Результат", style="Main.TLabel").grid(row=6, column=0, columnspan=2, sticky="w", pady=(5, 8))
        result_holder = tk.Frame(panel, bg="#ffffff")
        result_holder.grid(row=7, column=0, columnspan=2, sticky="nsew")
        panel.rowconfigure(7, weight=1)
        self.output = tk.Text(result_holder, height=6, wrap="word", font=("DejaVu Sans Mono", 11),
                              bg="#f8fafc", fg="#15263c", relief="solid", bd=1, padx=12, pady=12)
        self.output.pack(side="left", fill="both", expand=True)
        scroll = ttk.Scrollbar(result_holder, orient="vertical", command=self.output.yview)
        scroll.pack(side="right", fill="y")
        self.output.configure(yscrollcommand=scroll.set, state="disabled")
        ttk.Label(panel, textvariable=self.status, style="Main.TLabel").grid(
            row=8, column=0, columnspan=2, sticky="w", pady=(12, 0))
        self.bind("<Return>", lambda _e: self.calculate())
        self._update_fields()

    def _entry(self, panel, row, label, variable):
        ttk.Label(panel, text=label, style="Main.TLabel").grid(row=row, column=0, sticky="w", pady=(9, 9), padx=(0, 22))
        field = ttk.Entry(panel, textvariable=variable, font=("DejaVu Sans Mono", 11))
        field.grid(row=row, column=1, sticky="ew", pady=(9, 9))
        return field

    def _update_fields(self):
        is_root = self.operation_label.get() == "Целый корень"
        if is_root:
            self.second_entry.state(["disabled"])
        else:
            self.second_entry.state(["!disabled"])

    def _show_result(self, text):
        self.output.configure(state="normal")
        self.output.delete("1.0", "end")
        self.output.insert("1.0", text)
        self.output.configure(state="disabled")

    def calculate(self):
        operation = dict(OPERATIONS)[self.operation_label.get()]
        try:
            self.last_result = self.backend.calculate(self.number_a.get(), self.number_b.get(), operation)
        except (BigIntError, ValueError) as error:
            self.last_result = ""
            self._show_result("Ошибка: " + str(error))
            self.status.set("Вычисление не выполнено")
            return
        self._show_result(self.last_result)
        self.status.set("Вычисление выполнено успешно")

    def save(self):
        if not self.last_result:
            messagebox.showwarning("Сохранение", "Сначала выполните вычисление.")
            return
        file = filedialog.asksaveasfilename(title="Сохранить результат", defaultextension=".txt",
                                            filetypes=[("Текстовый файл", "*.txt")])
        if not file:
            return
        operation = self.operation_label.get()
        try:
            with open(file, "w", encoding="utf-8") as handle:
                handle.write(f"Операция: {operation}\nПервое число: {self.number_a.get()}\n")
                if operation != "Целый корень":
                    handle.write(f"Второе число: {self.number_b.get()}\n")
                handle.write(f"Результат:\n{self.last_result}\n")
        except OSError as error:
            messagebox.showerror("Ошибка файла", str(error))
        else:
            self.status.set("Результат сохранён: " + Path(file).name)


if __name__ == "__main__":
    app = CalculatorApp()
    app.mainloop()
