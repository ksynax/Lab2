import re
import subprocess
import sys
import tempfile
from pathlib import Path


def check(puzzle, answer):
    assert re.fullmatch("".join(
        "[0-9]" if "A" <= c <= "Z" else re.escape(c) for c in puzzle
    ), answer), (puzzle, answer)

    digits = {}
    letters = {}
    for letter, digit in zip(puzzle, answer):
        if "A" <= letter <= "Z":
            assert digits.setdefault(letter, digit) == digit, (puzzle, answer)
            assert letters.setdefault(digit, letter) == letter, (puzzle, answer)

    left, right = answer.split("=")
    words = [word.strip() for word in left.split("+")] + [right.strip()]
    assert all(len(word) == 1 or word[0] != "0" for word in words), answer
    # Python's integers hold the whole number, independently of the C solver.
    numbers = list(map(int, words))
    assert sum(numbers[:-1]) == numbers[-1], answer
    return digits


def run(exe, path):
    return subprocess.run([exe, str(path)], capture_output=True, text=True)


exe = sys.argv[1] if len(sys.argv) > 1 else "build/Lab2_YAP"
sample_file = Path(__file__).with_name("puzzles.txt")
samples = sample_file.read_text().splitlines()
res = run(exe, sample_file)
assert res.returncode == 0 and not res.stderr, res.stderr
answers = res.stdout.splitlines()
assert len(answers) == len(samples), answers
for puzzle, answer in zip(samples, answers):
    check(puzzle, answer)

cases = [
    "  A+B = A\t",
    "A + B + C = D",
    "A + A + A + A + A + A = B",
    " A\t+ B= C ",
    "A" * 4096 + " + B = C" + "D" * 4095 + "E",
]
bad_cases = [
    "A + B = BA",                           # Would require a leading zero.
    "A + A = B + C",
    "A + B + C + D + E + F + G + H = I",
    "AB + CDE + FGH = IJK",
    "A + B = C = D",
]

with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp) / "puzzles.txt"
    path.write_bytes(("\r\n\r\n" + "\r\n\r\n".join(cases)).encode("ascii"))
    res = run(exe, path)
    assert res.returncode == 0 and not res.stderr, res.stderr
    answers = res.stdout.splitlines()
    assert len(answers) == len(cases), answers
    for i, (puzzle, answer) in enumerate(zip(cases, answers)):
        digits = check(puzzle, answer)
        if i == 0:
            assert digits["B"] == "0", answer

    path.write_text("\n".join(bad_cases + [samples[0]]), encoding="ascii")
    res = run(exe, path)
    assert res.returncode == 1, res
    assert len(res.stderr.splitlines()) == len(bad_cases), res.stderr
    check(samples[0], res.stdout.rstrip("\n"))

print(f"OK: {len(samples) + len(cases)} solvable and {len(bad_cases)} invalid or unsolvable puzzles")
