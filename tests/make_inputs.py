"""Creates the SYNTHETIC test inputs (not real sensor data)."""
from pathlib import Path
H = "sample_id,timestamp,sensor,value,threshold,status\n"
def row(i, hour, value="42", thr="60", sensor="voltage", status="open"):
    return f"SYN-{i},2026-01-01T{hour:02d}:00:00Z,{sensor},{value},{thr},{status}\n"
cases = {
 "empty_file": "",
 "header_only": H,
 "missing_value": H + row(1,8) + row(2,9,value="") + row(3,10),
 "missing_sample": H + row(1,8) + row(2,9) + row(3,12),
 "out_of_range": H + row(1,8,value="-1") + row(2,9,value="101") + row(3,10,value="9999"),
 "boundaries": H + row(1,8,value="0") + row(2,9,value="100",thr="100")
               + row(3,10,value="60") + row(4,11,value="61"),
 "non_numeric": H + row(1,8,value="abc") + row(2,9,value="NaN") + row(3,10,value="12V"),
 "bad_fields": H + row(1,8,sensor="pressure") + row(2,9,status="done") + row(3,10,thr="150"),
 "duplicate_time": H + row(1,8) + row(2,8),
 "bad_header": "id,value\n1,2\n",
}
d = Path(__file__).parent / "inputs"
d.mkdir(exist_ok=True)
for name, text in cases.items():
    (d / f"{name}.csv").write_text(text)
