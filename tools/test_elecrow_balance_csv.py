"""Host-side frame integrity checks; no device or dependencies required."""
import unittest

from tools.elecrow_balance_csv import GROUPS, snapshots


def frame(tick=42):
    yield f"BALANCE_WORLD_V1 tick={tick} living=2 seed=43"
    yield f"BALANCE_DEATHS_V1 tick={tick} old_age=0"
    for group in sorted(GROUPS):
        count = 2 if group == "founders" else 0
        yield (
            f"BALANCE_HEALTH_V1 tick={tick} group={group} count={count}"
            f" health_sum={count * 90} hunger_sum={count * 10}"
            f" thirst_sum=0 fatigue_sum=0"
        )
    for strain in range(2):
        yield f"BALANCE_DISEASE_V1 tick={tick} strain={strain} introductions=0"
    yield f"BALANCE_END_V1 tick={tick}"


class BalanceExportTests(unittest.TestCase):
    def test_complete_frame_and_empty_cohorts(self):
        row, = snapshots(frame())
        self.assertEqual(row["founders_health_mean"], 90)
        self.assertIsNone(row["mortals_health_mean"])
        self.assertEqual(row["strain_0_introductions"], 0)

    def test_partial_frame_is_not_exported(self):
        self.assertEqual(list(snapshots(list(frame())[:-1])), [])

    def test_missing_cohort_rejected(self):
        lines = [line for line in frame() if "group=infant " not in line]
        self.assertEqual(list(snapshots(lines)), [])

    def test_duplicate_ticks_retained(self):
        self.assertEqual(len(list(snapshots([*frame(), *frame()]))), 2)

    def test_mixed_tick_rejected(self):
        lines = list(frame())
        lines[1] = lines[1].replace("tick=42", "tick=43")
        self.assertEqual(list(snapshots(lines)), [])


if __name__ == "__main__":
    unittest.main()
