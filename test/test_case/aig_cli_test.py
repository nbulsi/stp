"""Exercise AIGER round-trip and dependency replacement."""
import itertools
import pathlib
import re
import subprocess
import sys
import tempfile


def simulate(path, inputs):
    header, *records = path.read_text().splitlines()
    tag, _, ninputs, latches, noutputs, ngates = header.split()
    assert tag == "aag" and int(ninputs) == len(inputs) and latches == "0"
    values = {0: False}
    for record, value in zip(records[:len(inputs)], inputs):
        values[int(record) // 2] = value

    def signal(literal):
        return values[literal // 2] ^ bool(literal % 2)

    first_gate = len(inputs) + int(noutputs)
    for record in records[first_gate:first_gate + int(ngates)]:
        lhs, left, right = map(int, record.split())
        values[lhs // 2] = signal(left) and signal(right)
    return tuple(signal(int(record)) for record in records[len(inputs):first_gate])


def check_mockturtle(stp, work):
    source = work / "xor.aag"
    source.write_text("aag 5 2 0 2 3\n2\n4\n11\n10\n6 2 5\n8 3 4\n10 7 9\n")
    result = subprocess.run([str(stp), "-c",
        "read_aiger xor.aag; dep --aig --experiment-one -o xor-result.aag"],
        cwd=work, check=True, capture_output=True, text=True)
    assert "[e]" not in result.stdout, result.stdout
    assert "[mockturtle 1]" in result.stdout and "STP AND=" in result.stdout, result.stdout
    for assignment in itertools.product((False, True), repeat=2):
        assert simulate(source, assignment) == simulate(work / "xor-result.aag", assignment)


def check_idsd(stp, work):
    # The last AND repeats a constraint implied by h=(a&!b)|(c&d&!e).
    # The extra output b&e is a divisor correlated with the five cut leaves.
    source = work / "idsd.aag"
    source.write_text(
        "aag 12 5 0 3 7\n2\n4\n6\n8\n10\n22\n23\n24\n"
        "12 5 2\n14 8 6\n16 14 11\n18 17 13\n20 7 3\n22 21 19\n24 10 4\n"
    )
    result = subprocess.run([str(stp), "-c",
        "read_aiger idsd.aag; dep --aig --experiment-one --idsd -o idsd-result.aag"],
        cwd=work, check=True, capture_output=True, text=True)
    assert "[e]" not in result.stdout, result.stdout
    assert "STP decomposition: IDSD" in result.stdout, result.stdout
    counts = re.search(r"IDSD: attempted=(\d+) synthesized=(\d+) skipped=(\d+)", result.stdout)
    assert counts and 0 < int(counts[2]) <= int(counts[1]), result.stdout
    for assignment in itertools.product((False, True), repeat=5):
        assert simulate(source, assignment) == simulate(work / "idsd-result.aag", assignment)


def main():
    stp = pathlib.Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as directory:
        work = pathlib.Path(directory)
        original = work / "original.aag"
        # Both polarities of the root are outputs. The final AND repeats input 1.
        original.write_text(
            "aag 6 3 0 2 3\n2\n4\n6\n12\n13\n8 4 2\n10 8 6\n12 10 2\n"
            "i0 x\no0 positive\no1 negative\n"
        )
        result = subprocess.run([str(stp), "-c",
            "aig read_aiger original.aag; dep --aig --experiment-one -o rewritten.aig; "
            "read_aiger rewritten.aig; write_aiger rewritten.aag; dep -f 8 -d 1000"],
            cwd=work, check=True, capture_output=True, text=True)
        assert "[e]" not in result.stdout, result.stdout
        assert "AND=3 PI=3 PO=2 levels=3" in result.stdout, result.stdout
        assert "STP decomposition: paper" in result.stdout, result.stdout
        assert "AND=2 PI=3 PO=2 levels=2" in result.stdout, result.stdout
        assert result.stdout.endswith("dependency truth table (11...1 -> 00...0): 10\n"), result.stdout

        rewritten = work / "rewritten.aag"
        assert "o1 negative" in rewritten.read_text()
        experiment = subprocess.run([str(stp), "-c",
            "read_aiger original.aag; dep --aig --experiment-two -o post.aag"],
            cwd=work, check=True, capture_output=True, text=True)
        assert "[e]" not in experiment.stdout, experiment.stdout
        assert "[mockturtle 2] AND 2 -> 2" in experiment.stdout, experiment.stdout
        for assignment in itertools.product((False, True), repeat=3):
            expected = simulate(original, assignment)
            assert simulate(rewritten, assignment) == expected, assignment
            assert simulate(work / "post.aag", assignment) == expected, assignment
        check_mockturtle(stp, work)
        check_idsd(stp, work)


if __name__ == "__main__":
    main()
