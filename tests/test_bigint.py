import math
import random
import sys
import unittest
from pathlib import Path

APP = Path(__file__).resolve().parents[1] / 'app'
sys.path.insert(0, str(APP))
from bigint_wrapper import BigIntLibrary, BigIntError

backend = BigIntLibrary()


def result(a, b, op):
    return backend.calculate(str(a), str(b), op)


def div_expected(a, b):
    q = abs(a) // abs(b)
    if (a < 0) ^ (b < 0): q = -q
    r = a - q * b
    return f'Частное: {q}\nОстаток: {r}'


class TestBigInt(unittest.TestCase):
    def test_known_examples(self):
        self.assertEqual(result(999999999, 1, 1), '1000000000')
        self.assertEqual(result(1000000000, 1, 2), '999999999')
        self.assertEqual(result(1234567890, 987654321, 3), '1219326311126352690')
        self.assertEqual(result(12345, 12, 4), 'Частное: 1028\nОстаток: 9')
        self.assertEqual(result(7, -3, 4), 'Частное: -2\nОстаток: 1')
        self.assertEqual(result(15, '', 5), '3')
        self.assertEqual(result(-12, 5, 1), '-7')
        self.assertEqual(result(-12, -3, 3), '36')
        self.assertEqual(result(-1, 1, 0), '-1')
        self.assertEqual(result(0, 0, 1), '0')

    def test_bad_input(self):
        for args in [('12a', '4', 1), ('', '4', 1), ('-', '2', 1), ('2', '0', 4), ('-1', '', 5)]:
            with self.subTest(args=args), self.assertRaises(BigIntError):
                backend.calculate(*args)

    def test_random(self):
        rng = random.Random(126)
        for _ in range(125):
            digits_a, digits_b = rng.randint(1, 90), rng.randint(1, 50)
            a = rng.randint(0, 10 ** digits_a)
            b = rng.randint(1, 10 ** digits_b)
            if rng.randint(0, 1): a = -a
            if rng.randint(0, 1): b = -b
            self.assertEqual(result(a, b, 0), str((a > b) - (a < b)))
            self.assertEqual(result(a, b, 1), str(a + b))
            self.assertEqual(result(a, b, 2), str(a - b))
            self.assertEqual(result(a, b, 3), str(a * b))
            self.assertEqual(result(a, b, 4), div_expected(a, b))

    def test_input_boundaries(self):
        for value in ('+1', ' 1', '1 ', '1.0', '１２', '1\x002'):
            with self.subTest(value=value), self.assertRaises(BigIntError):
                backend.calculate(value, '1', 1)
        with self.assertRaises(BigIntError):
            backend.calculate('1', '2\x003', 1)
        with self.assertRaises(BigIntError):
            backend.calculate('1', '2', 6)
        self.assertEqual(result('-0000', '000', 0), '0')
        self.assertEqual(result('00012', '-00012', 1), '0')

    def test_division_signs(self):
        for a in (0, 1, -1, 7, -7, 10**90 - 1, -(10**90 - 1)):
            for b in (1, -1, 3, -3, 10**45 + 1, -(10**45 + 1)):
                with self.subTest(a=a, b=b):
                    self.assertEqual(result(a, b, 4), div_expected(a, b))

    def test_block_boundaries(self):
        for n in (1, 2, 5, 20):
            boundary = 10 ** (9 * n)
            for a in (boundary - 1, boundary, boundary + 1):
                self.assertEqual(result(a, 1, 1), str(a + 1))
                self.assertEqual(result(a, 1, 2), str(a - 1))
                self.assertEqual(result(a, a, 3), str(a * a))
                for delta in (-1, 0, 1):
                    value = a * a + delta
                    self.assertEqual(result(value, '', 5), str(math.isqrt(value)))

    def test_sqrt(self):
        rng = random.Random(42)
        for digits in (1, 2, 3, 9, 30, 60, 90, 170):
            for _ in range(5):
                a = rng.randint(0, 10 ** digits)
                self.assertEqual(result(a, '', 5), str(math.isqrt(a)))
        self.assertEqual(result(0, '', 5), '0')
        self.assertEqual(result(1, '', 5), '1')

    def test_big_values(self):
        a = 10**240 + 10**120 + 5
        b = 10**116 + 3
        self.assertEqual(result(a, b, 3), str(a * b))
        self.assertEqual(result(a, b, 4), div_expected(a, b))
        self.assertEqual(result(a * a, '', 5), str(a))

if __name__ == '__main__':
    unittest.main()
