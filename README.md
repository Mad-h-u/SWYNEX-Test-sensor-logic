# SWYNEX Task 03: Test sensor logic (simulated sensor monitor)

All inputs are fictional or synthetic. No hardware or real systems are used.

## Run
Needs gcc and Python 3 (tested on Ubuntu 24.04, gcc 13.3.0, Python 3.12.3).

    python3 run_tests.py

## Files
- `data/` supplied inputs, unchanged (`mock-input.json` holds the same 24 records as the CSV; it is not used by the tests)
- `src/monitor.c` sensor logic
- `tests/make_inputs.py` creates the synthetic inputs in `tests/inputs/`
- `run_tests.py` builds, runs and compares
- `output/test_results.csv` results in the validation-template columns
- `output/test_log.txt` evidence; `output/T*_output.csv` per-row results

## Workflow
practice-data.csv / synthetic CSV -> monitor.c -> per-row CSV + summary -> run_tests.py -> results and log

No preceding task output was available, so a small baseline monitor was built from the supplied input.

## Fields
sample_id (text), timestamp (UTC, YYYY-MM-DDTHH:MM:SSZ), sensor, value, threshold, status.
The supplied data dictionary gives no physical units for value or threshold, so none are assumed.

## Assumptions (mine, not given in the brief)
- value and threshold must be within 0..100, the same for all sensors
- ALARM only when value > threshold; equal is NORMAL
- one sample per hour across the whole stream (not per sensor)
- sensors: voltage, current, temperature; statuses: open, pending, closed
- status is checked but does not affect the result
- missing values are reported, never filled in

Each row gets one result: MISSING, INVALID, OUT_OF_RANGE, ALARM or NORMAL.
An empty field is reported first. A timing fault makes the row INVALID.

## Results
12 of 12 cases passed. On the practice data: 11 NORMAL, 13 ALARM, no missing or out-of-range rows.
Missing and out-of-range behaviour is therefore shown with synthetic inputs.

## Limitations
- Host simulation only: no drivers, ADC, interrupts or real-time timing were tested
- Missing samples before the first or after the last row cannot be detected
- A row with a bad timestamp can also show up as a gap before the next good row
- Simple CSV only (no quoted fields); lines must be under 511 characters
- No sensor-specific ranges, noise filtering or hysteresis
