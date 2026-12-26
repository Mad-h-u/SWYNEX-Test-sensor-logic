"""Builds the monitor, runs every case, records expected vs observed."""
import csv, subprocess, sys
from pathlib import Path
root = Path(__file__).parent
exe = root / "output" / "monitor"
(root / "output").mkdir(exist_ok=True)
subprocess.run(["gcc","-std=c99","-Wall","-Wextra","-Werror","-pedantic",
                str(root/"src"/"monitor.c"),"-o",str(exe),"-lm"], check=True)
subprocess.run([sys.executable, str(root/"tests"/"make_inputs.py")], check=True)

def s(rows, normal=0, alarm=0, rng=0, missing=0, invalid=0, gaps=0, timing=0):
    return (f"rows={rows} normal={normal} alarm={alarm} range={rng} "
            f"missing={missing} invalid={invalid} gaps={gaps} timing={timing}")
# id, description, input, expected (worked out by hand from the rules in README)
T = "tests/inputs/"
cases = [
 ("T01","Normal input (24 practice rows)","data/practice-data.csv", s(24,normal=11,alarm=13)),
 ("T02","Missing or empty input: 0-byte file",T+"empty_file.csv","error=empty_file"),
 ("T03","Constraint violation: values -1, 101, 9999",T+"out_of_range.csv", s(3,rng=3)),
 ("T04","Header with no samples",T+"header_only.csv","error=no_samples"),
 ("T05","Empty value field",T+"missing_value.csv", s(3,normal=2,missing=1)),
 ("T06","Two hourly samples absent",T+"missing_sample.csv", s(3,normal=3,gaps=2)),
 ("T07","Boundaries 0, 100, equal and above threshold",T+"boundaries.csv", s(4,normal=3,alarm=1)),
 ("T08","Non-numeric values",T+"non_numeric.csv", s(3,invalid=3)),
 ("T09","Unknown sensor/status, bad threshold",T+"bad_fields.csv", s(3,invalid=3)),
 ("T10","Duplicate timestamp",T+"duplicate_time.csv", s(2,normal=1,invalid=1,timing=1)),
 ("T11","Wrong header",T+"bad_header.csv","error=bad_header"),
 ("T12","Input file does not exist",T+"nope.csv","error=cannot_open"),
]
results, log = [], []
for tid, name, path, expected in cases:
    out = f"output/{tid}_output.csv"
    (root/out).unlink(missing_ok=True)
    p = subprocess.run([str(exe.resolve()), path, out], cwd=root, capture_output=True, text=True)
    observed = p.stdout.strip()
    code = 1 if expected.startswith("error=") else 0
    ok = observed == expected and p.returncode == code
    ev = f"output/test_log.txt ({tid})" + (f"; {out}" if (root/out).exists() else "")
    results.append([tid,name,expected,observed,"PASS" if ok else "FAIL",ev])
    log.append(f"{tid} {name}\n  input:    {path}\n  expected: {expected} (exit {code})\n"
               f"  observed: {observed} (exit {p.returncode})\n  {'PASS' if ok else 'FAIL'}\n")
with open(root/"output"/"test_results.csv","w",newline="") as fh:
    w = csv.writer(fh)
    w.writerow("test_id,test_case,expected,observed,pass_fail,evidence".split(","))
    w.writerows(results)
passed = sum(r[4] == "PASS" for r in results)
log.append(f"{passed}/{len(results)} passed\n")
(root/"output"/"test_log.txt").write_text("\n".join(log))
print("\n".join(log))
sys.exit(passed != len(results))
