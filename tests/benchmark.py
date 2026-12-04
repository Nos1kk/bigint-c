"""Повторяемое измерение времени операций библиотеки (без GUI)."""
import random
import statistics
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'app'))
from bigint_wrapper import BigIntLibrary
lib = BigIntLibrary()
rng = random.Random(2206)


def gen_number(n):
    return str(rng.randrange(1, 10)) + ''.join(str(rng.randrange(10)) for _ in range(n - 1))

for digits in (9, 90, 900):
    a = gen_number(digits)
    b = gen_number(digits)
    row = {'digits': digits}
    for name, operation in [('add_ms', 1), ('mul_ms', 3), ('div_ms', 4)]:
        lib.calculate(a, b, operation)
        count = 50 if digits < 100 else 15
        values=[]
        for _ in range(count):
            start=time.perf_counter_ns()
            lib.calculate(a, b, operation)
            values.append((time.perf_counter_ns()-start)/1_000_000)
        row[name] = round(statistics.median(values), 5)
    print(row)
