#!/usr/bin/env python3
import argparse
import bisect
import os
import random
import subprocess
import sys
import tempfile

MAX_KEY = 4294967295


def reference(lines):
    # Implementacao ingenua: dicionario de contagens + lista ordenada das chaves distintas.
    count = {}
    keys = []
    output = []
    for line in lines:
        p = line.split()
        if not p:
            continue
        if p[0] == "INC":
            k = int(p[1])
            if k in count:
                count[k] += 1
            else:
                count[k] = 1
                bisect.insort(keys, k)
        elif p[0] == "REM":
            k = int(p[1])
            if k in count:
                count[k] -= 1
                if count[k] == 0:
                    del count[k]
                    keys.pop(bisect.bisect_left(keys, k))
        elif p[0] == "SUC":
            output.append(line)
            i = bisect.bisect_right(keys, int(p[1]))
            output.append(str(keys[i]) if i < len(keys) else "inf")
        elif p[0] == "PRE":
            output.append(line)
            i = bisect.bisect_left(keys, int(p[1]))
            output.append(str(keys[i - 1]) if i > 0 else "-inf")
        elif p[0] == "IMP":
            output.append(line)
            output.append(", ".join(str(k) for k in keys for _ in range(count[k])))
    return "\n".join(output) + "\n"


def make_key_generator(rng, style):
    if style == "tiny":
        return lambda: rng.randint(0, 20)
    if style == "small":
        return lambda: rng.randint(0, 1000)
    if style == "edges":
        edges = [0, 1, 2, 255, 256, 257, 65535, 65536, 65537, 2**24 - 1, 2**24,
                 2**31 - 1, 2**31, MAX_KEY - 2, MAX_KEY - 1, MAX_KEY]
        return lambda: rng.choice(edges)
    if style == "wide":
        return lambda: rng.randint(0, MAX_KEY)
    if style == "clustered":
        bases = [rng.randint(0, MAX_KEY) for _ in range(5)]
        return lambda: min(MAX_KEY, max(0, rng.choice(bases) + rng.randint(-40, 40)))
    # "bytes": chaves que diferem em um unico byte (exercita a tabulacao)
    base = rng.randint(0, MAX_KEY)

    def gen():
        b = rng.randint(0, 3)
        return (base & ~(255 << (8 * b))) | (rng.randint(0, 255) << (8 * b))
    return gen


def generate(rng, n_ops):
    style = rng.choice(["tiny", "small", "edges", "wide", "clustered", "bytes"])
    key = make_key_generator(rng, style)
    weights = rng.choice([(5, 2, 2, 2, 1), (3, 4, 2, 2, 1), (8, 1, 2, 2, 1), (2, 6, 1, 1, 1)])
    ops = ["INC", "REM", "SUC", "PRE", "IMP"]
    lines = []
    for _ in range(n_ops):
        op = rng.choices(ops, weights)[0]
        lines.append(op if op == "IMP" else f"{op} {key()}")
    lines.append("IMP")
    return lines


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-n", "--cases", type=int, default=300)
    ap.add_argument("-e", "--exe", default="./programa")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--save-failures", action="store_true")
    args = ap.parse_args()

    failures = 0
    with tempfile.TemporaryDirectory() as tmp:
        for case in range(args.cases):
            rng = random.Random(args.seed * 100003 + case)
            n_ops = rng.choice([5, 20, 60, 200, 1000, 4000])
            lines = generate(rng, n_ops)
            input_text = "\n".join(lines) + "\n"
            expected = reference(lines)
            path = os.path.join(tmp, "input.in")
            with open(path, "w", newline="\n") as f:
                f.write(input_text)
            r = subprocess.run([args.exe, path], capture_output=True, text=True)
            if r.returncode != 0 or r.stdout != expected:
                failures += 1
                print(f"FAILED case {case} (ops={n_ops}, rc={r.returncode})")
                if r.stderr:
                    print(r.stderr[:600])
                if args.save_failures:
                    os.makedirs("tests", exist_ok=True)
                    base = os.path.join("tests", f"stress_failure_{args.seed}_{case}")
                    with open(base + ".in", "w", newline="\n") as f:
                        f.write(input_text)
                    with open(base + ".out", "w", newline="\n") as f:
                        f.write(expected)
                    print(f"  saved to {base}.in/.out")
    print(f"{args.cases - failures}/{args.cases} cases ok")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
