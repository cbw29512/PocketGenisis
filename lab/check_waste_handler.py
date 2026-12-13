"""Read actual C++ waste transfer receipt and career attribution."""
import sys
from pathlib import Path
from audit_waste_handler import paid_rows, FIELDS
from observatory_evidence import rows
root = Path(sys.argv[1])
paid = list(paid_rows(root, "seed-47"))
if len(paid) != 1 or paid[0][1:] != (3, 15):
    raise RuntimeError("Actual paid waste handler receipt missing")
records = list(rows(root / "seed-47.pollution.csv", FIELDS))
if len(records) != 2:
    raise RuntimeError("Actual waste source or transfer missing")
deposit, transfer = records
if (deposit["event"], deposit["burden_before"], deposit["burden_after"],
        transfer["event"], transfer["tile"], transfer["burden_before"], transfer["burden_after"],
        transfer["destination_before"], transfer["destination_after"], transfer["waste_handler_level"]) != (
        "1", "0", "6", "6", deposit["tile"], "6", "5", "0", "1", "5"):
    raise RuntimeError("Actual relocation did not conserve source and destination")
if int(transfer["destination_plus_one"]) != int(transfer["tile"])+2:
    raise RuntimeError("Actual relocation did not follow adjoining disposal land")
print("PASS actual paid waste handler receipt and conserved spatial stock")
