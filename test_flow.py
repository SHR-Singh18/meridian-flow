"""Independent exhaustive oracle for small 2 x 2 networks."""
from itertools import product
from pathlib import Path
import random
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent


class FlowTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(folder.cleanup)
        cls.exe = Path(folder.name) / 'meridian'
        subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-O2', str(ROOT / 'main.cpp'),
                        '-o', str(cls.exe)], check=True)

    def solve(self, data, invalid=False):
        sample = self.exe.parent / 'test.txt'
        sample.write_text(data)
        task = subprocess.run([str(self.exe), str(sample)], text=True, capture_output=True, timeout=3)
        if invalid:
            self.assertNotEqual(task.returncode, 0)
            return
        self.assertEqual(task.returncode, 0, task.stderr)
        lines = task.stdout.splitlines()
        metrics = [int(line.split()[1]) for line in lines[:3]]
        routes = {(a, b): int(n) for _, a, b, n in (r.split() for r in lines[3:])}
        return metrics, routes

    def test_greedy_trap(self):
        # Sending A to X first looks cheap but forces B to pay 100 for Y.
        result, _ = self.solve('supply A 1\nsupply B 1\ndemand X 1\ndemand Y 1\n'
                               'lane A X 1 1\nlane A Y 1 2\nlane B X 1 2\nlane B Y 1 100')
        self.assertEqual(result, [2, 0, 4])

    def test_disconnected(self):
        self.assertEqual(self.solve("supply A 7\ndemand X 3")[0], [0, 3, 0])

    def test_bad_input(self):
        for line in ('supply A 3', 'demand Y -5', 'lane C X 3 1', 'lane A X 2 -8', 'oops'):
            self.solve("supply A 4\ndemand X 2\n" + line, invalid=True)

    def test_random_against_brute_force(self):
        rng = random.Random(18)
        pairs = list(product("AB", "XY"))
        for _ in range(100):
            a, b, x, y = [rng.randrange(5) for _ in range(4)]
            caps = [rng.randrange(4) for _ in pairs]
            rates = [rng.randrange(10) for _ in pairs]
            data = f"supply A {a}\nsupply B {b}\ndemand X {x}\ndemand Y {y}\n"
            data += ''.join(f"lane {i} {j} {c} {r}\n" for (i, j), c, r in zip(pairs, caps, rates))
            def feasible(v):
                p, q, r, s = v
                return p+q <= a and r+s <= b and p+r <= x and q+s <= y
            def cost(v):
                return sum(n * rate for n, rate in zip(v, rates))
            options = product(*(range(c+1) for c in caps))
            neg_flow, price = min((-sum(v), cost(v)) for v in options if feasible(v))
            totals, routes = self.solve(data)
            actual = [routes.get(pair, 0) for pair in pairs]
            self.assertTrue(feasible(actual))
            self.assertTrue(all(0 <= n <= c for n, c in zip(actual, caps)))
            self.assertEqual(totals, [-neg_flow, x+y+neg_flow, price])
            self.assertEqual((sum(actual), cost(actual)), (-neg_flow, price))
