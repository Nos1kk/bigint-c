"""Python FFI-обёртка для библиотеки многоразрядной арифметики на C99."""
from __future__ import annotations

import ctypes
import os
import sys
from pathlib import Path

OP_COMPARE = 0
OP_ADD = 1
OP_SUBTRACT = 2
OP_MULTIPLY = 3
OP_DIVIDE = 4
OP_SQRT = 5

ERRORS = {
    1: "Введите целое число (только цифры и начальный минус).",
    2: "Недостаточно памяти для вычисления.",
    3: "Деление на ноль запрещено.",
    4: "Нельзя извлечь целый квадратный корень из отрицательного числа.",
    5: "Неизвестная операция.",
}


class BigIntError(ValueError):
    """Ошибка, возвращённая вычислительной библиотекой."""


class BigIntLibrary:
    def __init__(self, lib_path: str | os.PathLike[str] | None = None):
        if lib_path is None:
            base = Path(__file__).resolve().parents[1] / "build"
            name = "bigint.dll" if sys.platform == "win32" else (
                "libbigint.dylib" if sys.platform == "darwin" else "libbigint.so"
            )
            lib_path = base / name
            if not lib_path.is_file():
                raise FileNotFoundError(
                    "Библиотека не найдена. Выполните python tools/build.py в папке проекта."
                )
        self.lib = ctypes.CDLL(str(Path(lib_path).resolve()))
        self.lib.bigint_execute.argtypes = (
            ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int,
            ctypes.POINTER(ctypes.c_void_p),
        )
        self.lib.bigint_execute.restype = ctypes.c_int
        self.lib.bigint_free_string.argtypes = (ctypes.c_void_p,)
        self.lib.bigint_free_string.restype = None

    def calculate(self, left: str, right: str, operation: int) -> str:
        if operation not in range(6):
            raise BigIntError(ERRORS[5])
        if "\0" in left or (operation != OP_SQRT and "\0" in right):
            raise BigIntError(ERRORS[1])
        output = ctypes.c_void_p()
        code = self.lib.bigint_execute(
            left.encode("utf-8"),
            right.encode("utf-8"),
            operation,
            ctypes.byref(output),
        )
        try:
            if code:
                raise BigIntError(ERRORS.get(code, f"Ошибка библиотеки: {code}"))
            if not output.value:
                raise RuntimeError("Библиотека не вернула результат")
            return ctypes.string_at(output).decode("utf-8")
        finally:
            if output.value:
                self.lib.bigint_free_string(output)
