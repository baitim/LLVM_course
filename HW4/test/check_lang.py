"""Run the grammar examples and compare every drawn pixel with the HW1 program."""
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


def run(*args, env=None):
    return subprocess.run(args, text=True, capture_output=True, env=env, timeout=120)


def output(*args, env=None):
    result = run(*args, env=env)
    if result.returncode:
        sys.exit(f"{' '.join(map(str, args))} failed ({result.returncode})\n{result.stderr}")
    return result.stdout.strip()


def examples():
    expected = {
        "arithmetic": 255,
        "control": 9,
        "grid": 15,
        "functions": 132,
        "palette": -15466496,  # 0xFF140000
    }
    for name, value in expected.items():
        actual = output("./heatc", "--run", f"test/lang/{name}.heat")
        if actual != str(value):
            sys.exit(f"{name}: expected {value}, got {actual!r}")
        print(f"{name}: {actual}")


def diagnostics():
    cases = [
        ("fn main() {\n return @; }", ":2:9: unexpected character"),
        ("fn main() {\n let n = 1\n return n; }", ":3:2: syntax error"),
        ("fn main() { return 4294967296; }", "integer literal exceeds 32 bits"),
        ("fn main() { if (1) { let x = 5; } return x; }", "expected a local variable: x"),
        ("fn f(n) {} fn main() { return f(); }", "wrong argument count for f"),
        ("grid t[0]; fn main() {}", "grid size must be"),
        ("const k = 3; fn main() { k = 2; }", "expected a local variable: k"),
        ("fn main() { let n = 1; let n = 2; }", "name already declared: n"),
        ("fn main(x) {}", "expected entry point fn main()"),
    ]
    with TemporaryDirectory() as directory:
        source = Path(directory) / "bad.heat"
        for program, expected in cases:
            source.write_text(program)
            result = run("./heatc", "--emit-ir", source)
            if result.returncode != 1 or result.stdout or expected not in result.stderr:
                sys.exit(f"unexpected diagnostic for {program!r}\n{result.stderr}")
    print(f"diagnostics: {len(cases)} passed")


def graphics(frames):
    if frames <= 0:
        sys.exit("FRAMES must be positive")
    env = dict(os.environ, FRAMES=str(frames))
    reference = output("./app_ref", env=env)
    actual = output("./build/heatc_check", "--run", "app.heat", env=env)
    if not reference.startswith(f"frames {frames} hash ") or actual != reference:
        sys.exit(f"HW1: {reference!r}\nHeat: {actual!r}")
    print(f"HW1 and Heat: {actual}")


if __name__ == "__main__":
    examples()
    diagnostics()
    graphics(int(sys.argv[1]))
