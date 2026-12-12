"""Regression for persistent individual history over segment boundaries."""
import csv
import tempfile
import unittest
import zlib
import struct
from pathlib import Path

from observatory_pixel_segments import query, fatal_event
from audit_personality_prefix import meta
from observatory_live_checkpoint import BASE, HISTORY, MAGIC, live_pixel, committed_checkpoint, fnv1a
from observatory_live_world import live_world, FIELDS


class SegmentedPixelTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.info = dict(requested_seed="1", accepted_seed="42", cadence="43200",
                         source_revision="a"*40, profile_identity="123", rules_id="2",
                         mechanic_bits="0", ticks_per_year="43200")
        self.metadata(self.root / "run.meta", self.info)
        self.first = self.segment(0, 100)
        self.second = self.segment(100, 200)
        self.people(self.first, [(5, "birth", 3, 5, 0, 100),
                                 (100, "sample", 3, 5, 0, 80)])
        self.people(self.second, [(100, "sample", 3, 5, 0, 80),
                                  (170, "death", 3, 5, 2, 0)])
        self.write(self.first / "seed-1.research-rolls.csv",
                   ("tick", "pixel_id", "teacher_id", "roll"), [(80, 4, 3, 594)])
        self.write(self.second / "seed-1.research-rolls.csv",
                   ("tick", "pixel_id", "teacher_id", "roll"), [(120, 3, 0, 99)])

    def metadata(self, path, fields):
        path.write_text("".join(f"{k}={v}\n" for k, v in fields.items()), encoding="utf-8")

    def segment(self, start, end):
        path = self.root / "segments" / f"{start}-{end}.segment"
        path.mkdir(parents=True)
        self.metadata(path / "segment.meta", dict(self.info, schema="2", metrics_scope="segment",
                                                 status="year", start_tick=start, end_tick=end))
        return path

    def write(self, path, header, records):
        with path.open("w", newline="", encoding="utf-8") as stream:
            writer = csv.writer(stream)
            writer.writerow(header)
            writer.writerows(records)
        manifest = path.parent / "segment.meta"
        data = {k: v for k, v in meta(manifest).items() if not k.startswith("file_")}
        files = sorted(path.parent.glob("*.csv"))
        data["file_count"] = len(files)
        for index, item in enumerate(files):
            payload = item.read_bytes()
            data.update({f"file_{index}_name": item.name, f"file_{index}_bytes": len(payload),
                         f"file_{index}_crc32": zlib.crc32(payload)})
        self.metadata(manifest, data)

    def people(self, folder, records):
        self.write(folder / "seed-1.pixels.csv",
                   ("tick", "event", "pixel_id", "birth_tick", "death_cause", "health",
                    "name_v1", "parent1", "parent2", "new_stat"),
                   [(*r, f"Pixel #{r[2]}", 1, 2, 7) for r in records])

    def test_history_page_retains_deceased_and_escapes_evidence(self):
        from observatory_live_history_html import render_history
        result = query(self.root, 200, 3, limit=2)
        result["records"][0]["row"]["new_stat"] = "<script>alert(1)</script>"
        page = render_history(result)
        self.assertIn("Pixel #3", page)
        self.assertIn("dehydration", page)
        self.assertIn("Next evidence offset: 2", page)
        self.assertIn("&lt;script&gt;", page)
        self.assertNotIn("<script>", page)

    def test_fatal_event_identity_survives_segment_query(self):
        self.hazard_profile("spectrum_impact_version", "8")
        header = ("tick", "event", "pixel_id", "birth_tick", "death_cause",
                  "health", "name_v1", "parent1", "parent2",
                  "death_event_id", "death_event_kind")
        event = str((1 << 64) - 1)
        self.write(self.second / "seed-1.pixels.csv", header,
                   [(100, "sample", 3, 5, 0, 80, "Pixel #3", 1, 2, "", ""),
                    (170, "death", 3, 5, 11, 0, "Pixel #3", 1, 2, event, "asteroid")])
        result = query(self.root, 200, 3)
        self.assertEqual((result["death_event_id"], result["death_event_kind"]),
                         (event, "asteroid"))
        from observatory_live_history_html import render_history
        self.assertIn("asteroid", render_history(result))
        self.assertEqual(fatal_event({}, "death", 11), (None, None))
        for row, kind, cause in (
                ({"death_event_id": "7"}, "death", 11),
                ({"death_event_id": "7", "death_event_kind": "asteroid"}, "sample", 0),
                ({"death_event_id": "7", "death_event_kind": "nuclear_warfare"}, "death", 11),
                ({"death_event_id": "0", "death_event_kind": "hazard"}, "death", 9)):
            with self.subTest(row=row), self.assertRaises(ValueError):
                fatal_event(row, kind, cause)

    def test_delivery_and_parenthood_are_one_shared_event(self):
        from personality_replay import TAG, TRAITS
        from observatory_live_history_html import render_history
        self.hazard_profile("parenthood_policy_version", "1")
        fields = ("tick", "event", "pixel_id", "birth_tick", "death_cause", "health",
                  "name_v1", "parent1", "parent2")
        p3 = (5, "birth", 3, 5, 0, 100, "Pixel #3", 1, 2)
        p4 = (6, "birth", 4, 6, 0, 100, "Pixel #4", 1, 2)
        child = (120, "birth", 5, 120, 0, 100, "Pixel #5", 3, 4)
        fatal = (130, "death", 6, 130, 4, 0, "Pixel #6", 3, 4)
        def sample(tick, row):
            return (tick, "sample", *row[2:])
        self.write(self.first / "seed-1.pixels.csv", fields,
                   [p3, p4, sample(100, p3), sample(100, p4)])
        self.write(self.second / "seed-1.pixels.csv", fields,
                   [sample(100, p3), sample(100, p4), child, fatal,
                    sample(200, p3), sample(200, p4), sample(200, child)])
        receipt = ("tick", "pixel_id", "child_id", "event_id", "experience",
                   "before_curiosity", "after_curiosity",
                   *(phase + trait for phase in ("before_", "after_") for trait in TRAITS if trait != "curiosity"))
        def write_receipts(path, changes):
            self.write(path, receipt, [(*r, *([50] * 10)) for r in changes])
        changes = [(120, 3, 0, 123, 9, 51, 50),
                   (120, 3, 5, TAG | 5, 6, 50, 52),
                   (120, 4, 5, TAG | 5, 6, 67, 67)]
        write_receipts(self.first / "seed-1.personality-events.csv", [])
        path = self.second / "seed-1.personality-events.csv"
        write_receipts(path, changes)
        pages = [query(self.root, 200, i, "timeline") for i in (3, 4, 5, 6)]
        events = [[r for r in page["records"] if r.get("event_ref") == "delivery:5"] for page in pages[:3]]
        self.assertEqual([len(y) for y in events], [1, 1, 1])
        records = [y[0] for y in events]
        self.assertEqual([r["matched_as"] for r in records], [["parent1"], ["parent2"], ["pixel_id"]])
        self.assertTrue(all(r["evidence_refs"] == records[0]["evidence_refs"] for r in records))
        self.assertEqual(len(records[0]["personality_effects"]), 2)
        self.assertEqual(records[0]["personality_effects"][1]["row"]["after_curiosity"], "67")
        self.assertEqual(len([r for r in pages[0]["records"] if r["row"]["tick"] == "120"]), 2)
        self.assertIn("Parenthood personality receipt", render_history(pages[2]))
        death = next(r for r in pages[3]["records"] if r["event_ref"] == "delivery:6")
        self.assertEqual(death["row"]["death_cause"], "4")
        self.assertEqual(death["personality_effects"], [])
        # Reject duplicate, foreign-child, or foreign-parent receipt, even if
        # the selected page is earlier than the corrupted birth.
        for replacement in (
            changes + [changes[-1]],
            changes[:2] + [(120, 4, 7, TAG | 7, 6, 67, 67)],
            changes[:2] + [(120, 2, 5, TAG | 5, 6, 67, 67)],
            changes[:2] + [(120, 4, 5, TAG | 6, 6, 67, 67)],
        ):
            write_receipts(path, replacement)
            with self.assertRaisesRegex(ValueError, "[Pp]arenthood"):
                query(self.root, 200, 3, "timeline", end_tick=100)

    def test_guardianship_receipts_link_all_roles_across_checkpoint(self):
        self.hazard_profile("guardianship_evidence_version", "1")
        header = ("tick", "child_id", "previous_guardian_id", "guardian_id", "care")
        self.write(self.first / "seed-1.guardianship.csv", header, [(20, 3, 0, 1, "food")])
        with self.assertRaisesRegex(ValueError, "Missing required selected evidence"):
            query(self.root, 200, 3, "timeline")
        self.write(self.second / "seed-1.guardianship.csv", header, [(120, 3, 1, 2, "water")])
        result = query(self.root, 200, 3, "timeline")
        changes = [r for r in result["records"] if r["source_table"] == "guardianship"]
        self.assertEqual([(r["row"]["tick"], r["row"]["care"], r["matched_as"]) for r in changes],
                         [("20", "food", ["child_id"]), ("120", "water", ["child_id"])])
        self.assertEqual(changes[1]["row"]["previous_guardian_id"], "1")
        self.assertEqual(result["death_tick"], 170)
        self.write(self.second / "seed-1.guardianship.csv", header, [(120, 3, 1, 1, "water")])
        with self.assertRaisesRegex(ValueError, "Invalid guardianship evidence"):
            query(self.root, 200, 3, "timeline")

    def test_conception_timeline_contains_only_successful_actual_decisions(self):
        self.write(self.first / "seed-1.conception-rolls.csv",
                   ("tick", "initiator_id", "partner_id", "success"),
                   [(20, 3, 4, 0), (40, 4, 3, 1), (60, 5, 6, 1)])
        result = query(self.root, 200, 3, "timeline")
        records = [r for r in result["records"] if r["source_table"] == "conception-rolls"]
        self.assertEqual(len(records), 1)
        self.assertEqual(records[0]["row"]["tick"], "40")
        self.assertEqual(records[0]["matched_as"], ["partner_id"])

    def test_unified_disease_timeline_requires_sources_and_links_actual_death(self):
        from disease_episode_replay import severity_face, pulse_damage
        self.hazard_profile("disease_episode_version", "3")
        self.people(self.second, [(100, "sample", 3, 5, 0, 80),
                                  (180, "death", 3, 5, 5, 0)])
        level = severity_face(42, 3, 0, 60)
        header = tuple("tick pixel_id strain event health immunity_pulses infectious_contacts onset_tick severity health_before hunger thirst candidate_illness candidate_resistance".split())
        self.write(self.first / "seed-1.disease.csv", header,
                   [(60,3,0,"introduction",80,0,0,60,level,0,0,0,0,0)])
        with self.assertRaisesRegex(ValueError, "Missing required selected evidence"):
            query(self.root, 200, 3, "timeline")
        path = self.second / "seed-1.disease.csv"
        self.write(path, header,
                   [(120,3,0,"damage",80-pulse_damage(0,level,0,0),0,0,60,level,80,0,0,0,0),
                    (180,3,0,"damage",0,0,0,60,level,1,0,0,0,0),
                    (180,3,0,"fatal",0,0,0,0,0,0,0,0,0,0)])
        result = query(self.root, 200, 3, "timeline", start_tick=180)
        event = next(r for r in result["records"] if r["source_table"] == "disease")
        self.assertEqual(event["episode_ref"], "illness:3:0:60")
        self.assertIn("pixels:100:row:2", event["evidence_refs"])
        self.assertIn("illness:3:0:60", __import__("observatory_live_history_html").render_history(result))
        self.write(path, header, [])
        with self.assertRaises(ValueError):
            query(self.root, 200, 3, "timeline", end_tick=60)

    def test_chronological_timeline_merges_sources_and_keeps_same_tick_facets(self):
        self.write(self.first / "seed-1.disease.csv",
                   ("tick", "pixel_id", "event"),
                   [(60, 3, "transmission"), (61, 3, "damage"),
                    (80, 3, "recovery"), (90, 4, "fatal")])
        self.write(self.first / "seed-1.events.csv",
                   ("tick", "pixel_id", "event_kind"), [(80, 3, 1)])
        self.write(self.second / "seed-1.career-positions.csv",
                   ("tick", "pixel_id", "event"), [(120, 3, "assigned")])
        result = query(self.root, 200, 3, "timeline", limit=3)
        self.assertEqual([(r["row"]["tick"], r["source_table"]) for r in result["records"]],
                         [("5", "pixels"), ("60", "disease"), ("80", "disease")])
        self.assertEqual(result["next_offset"], 3)
        final = query(self.root, 200, 3, "timeline", offset=3, limit=3)
        self.assertEqual([(r["row"]["tick"], r["source_table"]) for r in final["records"]],
                         [("80", "events"), ("120", "career-positions"), ("170", "pixels")])
        self.assertIsNone(final["next_offset"])
        self.assertEqual(final["matched_rows"], 6)
        self.assertEqual(final["source_coverage"]["disease"],
                         {"segments_present": 1, "segments_missing": 1})
        self.assertEqual(final["coverage"], "partial")
        self.assertEqual(query(self.root, 200, 3, "timeline", start_tick=80,
                               end_tick=80)["matched_rows"], 2)
        from observatory_live_history_html import render_history
        self.assertIn("multiple receipts may describe one event", render_history(final))

    def polity(self, segment, frames):
        from audit_polity_membership import MEMBERSHIP
        records = []
        for tick, event, entries in frames:
            records.append((tick, event, 0, 0, 0, 0))
            records.extend((tick, event, *entry) for entry in entries)
        self.write(segment / "seed-1.polity-membership.csv",
                   ("tick", "event", "pixel_id", *MEMBERSHIP), records)

    def test_residence_timeline_preserves_moves_but_not_death_cleanup(self):
        self.hazard_profile("residence_evidence_version", "1")
        header = ("tick", "pixel_id", "site_slot", "since_tick", "event")
        self.write(self.first / "seed-1.residence.csv", header, [(20, 3, 0, 20, "admitted")])
        self.write(self.second / "seed-1.residence.csv", header, [
            (110, 3, 0, 20, "unusable"), (110, 3, 12, 110, "admitted"),
            (170, 3, 12, 110, "death")])
        result = query(self.root, 200, 3, "timeline")
        homes = [r for r in result["records"] if r["source_table"] == "residence"]
        self.assertEqual([(r["row"]["tick"], r["row"]["site_slot"], r["row"]["event"]) for r in homes],
                         [("20", "0", "admitted"), ("110", "0", "unusable"), ("110", "12", "admitted")])
        self.assertEqual(result["death_tick"], 170)
        self.write(self.second / "seed-1.residence.csv", header, [(110, 3, 12, 20, "admitted")])
        with self.assertRaisesRegex(ValueError, "Invalid residence evidence"):
            query(self.root, 200, 3, "timeline")

    def test_timeline_keeps_affiliation_changes_across_restart_but_not_death(self):
        first = (3, 10, 11, 3)
        second = (3, 20, 21, 3)
        other = (4, 20, 20, 1)
        self.polity(self.first, [(0, "boundary", []), (25, "change", [first]),
                                 (50, "change", [first, other]),
                                 (100, "boundary", [first, other])])
        self.polity(self.second, [(100, "boundary", [first, other]),
                                  (120, "change", [second, other]),
                                  (170, "change", [other]),
                                  (200, "boundary", [other])])
        result = query(self.root, 200, 3, "timeline")
        reports = [r for r in result["records"] if r["source_table"] == "polity-membership"]
        self.assertEqual([(r["row"]["tick"], r["row"]["polity_id_before"],
                           r["row"]["polity_id_after"], r["source_frame"]) for r in reports],
                         [("25", "0", "10", 2), ("120", "10", "20", 2)])
        self.assertEqual(query(self.root, 200, 3, "timeline", start_tick=110,
                               end_tick=150)["records"], [reports[1]])
        self.polity(self.second, [(100, "boundary", [second]), (200, "boundary", [second])])
        with self.assertRaisesRegex(ValueError, "restart discontinuity"):
            query(self.root, 200, 3, "timeline")

    def test_timeline_does_not_infer_affiliation_from_first_available_census(self):
        member = (3, 10, 10, 1)
        self.polity(self.second, [(100, "boundary", [member]),
                                  (120, "change", []), (200, "boundary", [])])
        result = query(self.root, 200, 3, "timeline")
        reports = [r for r in result["records"] if r["source_table"] == "polity-membership"]
        self.assertEqual([r["row"]["tick"] for r in reports], ["120"])
        self.assertEqual(result["source_coverage"]["polity-membership"],
                         {"segments_present": 1, "segments_missing": 1})

    def test_trade_timeline_uses_committed_receipt_roles(self):
        from audit_food_barter import AUTHORITY, FIELDS
        header = ("tick", "actor_id", "learner_id", "task", "community_id", "tile",
                  "food_before", "food_after", "water_before", "water_after",
                  "stage_before", "stage_after", *FIELDS, *AUTHORITY)
        def trade(tick, actor, learner, partner, source_chair):
            return (tick, actor, learner, "distribute", 1, 101, 40, 36, 3, 7, 2, 2,
                    partner, 2, 102, 30, 34, 50, 46, 4, 1, 2, source_chair, partner)
        self.write(self.first / "seed-1.farm-work.csv", header, [
            (10, 3, 4, "tend", 1, 101, 40, 40, 3, 3, 2, 3, *([0]*(len(FIELDS) + len(AUTHORITY)))),
            trade(20, 3, 7, 4, 5),
            trade(40, 4, 7, 3, 5),
        ])
        self.write(self.second / "seed-1.farm-work.csv", header, [
            trade(120, 4, 7, 5, 3),
            trade(140, 4, 3, 5, 8),
        ])
        result = query(self.root, 200, 3, "timeline")
        trades = [r for r in result["records"] if r["source_table"] == "farm-work"]
        self.assertEqual([(r["row"]["tick"], r["source_row"], r["matched_as"]) for r in trades],
                         [("20", 2, ["actor_id"]),
                          ("40", 3, ["barter_partner_id", "trade_destination_chair"]),
                          ("120", 1, ["trade_source_chair"])])
        self.assertEqual(result["death_tick"], 170)
        broken = list(trade(120, 4, 7, 5, 3))
        broken[7] = 37  # Food debit must match both sides of the exchange.
        self.write(self.second / "seed-1.farm-work.csv", header, [broken])
        with self.assertRaisesRegex(ValueError, "Unbalanced or ineligible barter"):
            query(self.root, 200, 3, "timeline")

    def test_legacy_work_without_barter_is_not_a_lifetime_event(self):
        self.write(self.first / "seed-1.farm-work.csv", ("tick", "actor_id", "learner_id"),
                   [(20, 3, 4)])
        result = query(self.root, 200, 3, "timeline")
        self.assertFalse(any(r["source_table"] == "farm-work" for r in result["records"]))
        self.write(self.first / "seed-1.farm-work.csv",
                   ("tick", "actor_id", "barter_units"), [(20, 3, 4)])
        with self.assertRaisesRegex(ValueError, "Incomplete barter receipt"):
            query(self.root, 200, 3, "timeline")

    def test_teacher_timeline_records_actual_knowledge_transfer_only(self):
        self.write(self.first / "seed-1.research-rolls.csv",
                   ("tick", "pixel_id", "teacher_id", "event_kind"),
                   [(20, 4, 3, 0), (30, 4, 3, 2), (40, 4, 3, 5),
                    (50, 3, 4, 5), (60, 4, 3, 3)])
        self.write(self.first / "seed-1.events.csv",
                   ("tick", "pixel_id", "event_kind"), [(50, 3, 5)])
        result = query(self.root, 200, 3, "timeline")
        teaching = [r for r in result["records"] if r["source_table"] == "research-rolls"]
        self.assertEqual([r["row"]["tick"] for r in teaching], ["40"])
        self.assertEqual(teaching[0]["matched_as"], ["teacher_id"])
        learning = [r for r in result["records"] if r["source_table"] == "events"]
        self.assertEqual([r["row"]["tick"] for r in learning], ["50"])

    def test_completed_material_delivery_appears_in_both_lifetime_roles(self):
        header = ("tick", "actor_id", "recipient_id", "destination", "goal")
        self.write(self.first / "seed-1.material-handoffs.csv", header,
                   [(20, 3, 4, 12, 13), (30, 3, 4, 13, 13),
                    (40, 4, 3, 15, 15), (50, 4, 5, 16, 16)])
        self.write(self.second / "seed-1.material-handoffs.csv", header,
                   [(120, 5, 3, 18, 19), (130, 5, 3, 19, 19)])
        result = query(self.root, 200, 3, "timeline")
        deliveries = [r for r in result["records"] if r["source_table"] == "material-handoffs"]
        self.assertEqual([r["row"]["tick"] for r in deliveries], ["30", "40", "130"])
        self.assertEqual([r["matched_as"] for r in deliveries],
                         [["actor_id"], ["recipient_id"], ["recipient_id"]])

    def test_manufacturing_milestones_in_lifetime_timeline(self):
        self.write(self.first / "seed-1.clothing-work.csv",
                   ("tick", "actor_id", "recipient_id", "personal_made", "recipient_received"),
                   [(20, 3, 4, 1, 2), (30, 3, 5, 2, 1),
                    (40, 4, 3, 5, 1), (50, 5, 3, 1, 2)])
        self.write(self.second / "seed-1.equipment-production.csv",
                   ("tick", "actor_id", "asset_id"), [(120, 3, 1), (140, 4, 2)])
        result = query(self.root, 200, 3, "timeline")
        clothing = [r for r in result["records"] if r["source_table"] == "clothing-work"]
        self.assertEqual([r["row"]["tick"] for r in clothing], ["20", "40"])
        self.assertEqual([r["matched_as"] for r in clothing],
                         [["actor_id"], ["recipient_id"]])
        gear = [r for r in result["records"] if r["source_table"] == "equipment-production"]
        self.assertEqual([r["row"]["asset_id"] for r in gear], ["1"])

    def test_paid_implement_craft_and_repair_are_lifetime_milestones(self):
        from audit_material_tools import FIELDS
        self.write(self.first / "seed-1.material-tools.csv", FIELDS,
                   [(20, 3, 1, 42, "craft", 2, 1, 0, 8),
                    (30, 3, 1, 42, "use", 1, 1, 8, 7),
                    (40, 4, 1, 52, "repair", 1, 0, 1, 8)])
        second = self.second / "seed-1.material-tools.csv"
        self.write(second, FIELDS, [(120, 3, 1, 42, "repair", 1, 0, 1, 8)])
        result = query(self.root, 200, 3, "timeline")
        work = [r for r in result["records"] if r["source_table"] == "material-tools"]
        self.assertEqual([(r["row"]["tick"], r["row"]["kind"], r["matched_as"]) for r in work],
                         [("20", "craft", ["actor_id"]), ("120", "repair", ["actor_id"])])
        self.assertEqual(result["source_coverage"]["material-tools"]["segments_missing"], 0)
        self.write(second, FIELDS, [(120, 3, 1, 42, "repair", 1, 1, 1, 8)])
        with self.assertRaisesRegex(ValueError, "Invalid local implement receipt"):
            query(self.root, 200, 3, "timeline")

    def test_retirement_and_support_milestones_exclude_window_changes(self):
        self.write(self.first / "seed-1.career-support.csv",
                   ("tick", "pixel_id", "storekeeper_id", "event"),
                   [(20, 3, 3, "window-open"), (30, 3, 4, "retired"),
                    (40, 4, 3, "retired-independent"), (50, 3, 3, "window-close")])
        self.write(self.second / "seed-1.career-support.csv",
                   ("tick", "pixel_id", "storekeeper_id", "event"),
                   [(120, 3, 0, "reentry")])
        result = query(self.root, 200, 3, "timeline")
        support = [r for r in result["records"] if r["source_table"] == "career-support"]
        self.assertEqual([r["row"]["event"] for r in support],
                         ["retired", "retired-independent", "reentry"])
        self.assertEqual([r["matched_as"] for r in support],
                         [["pixel_id"], ["storekeeper_id"], ["pixel_id"]])

    def test_treatment_provider_history_does_not_repeat_later_assessments(self):
        self.write(self.first / "seed-1.recovery.csv",
                   ("tick", "pixel_id", "provider_id", "kind"),
                   [(20, 4, 3, 4), (30, 4, 3, 2), (40, 4, 3, 3),
                    (50, 3, 4, 2), (60, 3, 3, 2)])
        result = query(self.root, 200, 3, "timeline")
        recovery = [r for r in result["records"] if r["source_table"] == "recovery"]
        self.assertEqual([r["row"]["tick"] for r in recovery], ["20", "50", "60"])
        self.assertEqual([r["matched_as"] for r in recovery],
                         [["provider_id"], ["pixel_id"], ["pixel_id"]])

    def test_military_service_receipts_are_in_timeline(self):
        header = ("tick", "pixel_id", "event", "grade_after")
        self.hazard_profile("military_service_history_version", "1")
        self.write(self.first / "seed-1.military-service-events.csv", header,
                   [(70, 3, "enlisted", 0), (90, 4, "promoted", 1)])
        with self.assertRaisesRegex(ValueError, "Missing required selected evidence"):
            query(self.root, 200, 3, "timeline")
        self.write(self.second / "seed-1.military-service-events.csv", header,
                   [(120, 3, "promoted", 1)])
        result = query(self.root, 200, 3, "timeline")
        military = [r for r in result["records"] if r["source_table"] == "military-service-events"]
        self.assertEqual([r["row"]["event"] for r in military], ["enlisted", "promoted"])
        self.assertEqual(result["source_coverage"]["military-service-events"],
                         {"segments_present": 2, "segments_missing": 0})

    def test_life_and_paging(self):
        result = query(self.root, 200, 3, limit=2)
        self.assertEqual(result["death_tick"], 170)
        self.assertEqual(result["observation_rows"], 4)
        self.assertEqual(result["next_offset"], 2)
        self.assertEqual(result["records"][0]["row"]["new_stat"], "7")
        final = query(self.root, 200, 3, offset=2, limit=2)
        self.assertEqual(final["records"][-1]["row"]["event"], "death")
        self.assertIsNone(final["next_offset"])

    def test_attribution_and_unavailable(self):
        result = query(self.root, 200, 3, "research-rolls")
        self.assertEqual([r["matched_as"] for r in result["records"]],
                         [["teacher_id"], ["pixel_id"]])
        absent = query(self.root, 200, 3, "disease")
        self.assertIsNone(absent["matched_rows"])
        self.assertEqual(absent["coverage"], "unavailable")

    def test_manufacturing_and_recovery_evidence_roles(self):
        fixtures = {
            "material-work": ("actor_id",),
            "material-handoffs": ("actor_id", "recipient_id"),
            "material-tools": ("actor_id",),
            "clothing-work": ("actor_id", "recipient_id"),
            "cordage-work": ("actor_id",),
            "manure-work": ("actor_id",),
            "manure-drops": ("actor_id",),
            "recovery": ("pixel_id", "provider_id"),
        }
        for table, roles in fixtures.items():
            with self.subTest(table=table):
                self.write(self.first / f"seed-1.{table}.csv", ("tick", *roles),
                           [(80, 3, *([4] if len(roles) == 2 else [])),
                            (81, *([4, 3] if len(roles) == 2 else [4])),
                            (82, 4, *([0] if len(roles) == 2 else []))])
                result = query(self.root, 200, 3, table)
                self.assertEqual(result["coverage"], "partial")
                self.assertEqual(result["segments_missing"], 1)
                self.assertEqual([r["matched_as"] for r in result["records"]],
                                 [[role] for role in roles])

    def test_unified_transaction_roles(self):
        fixtures = {
            "food-withdrawals": ("recipient_id", "provider_id"),
            "career-support": ("pixel_id", "storekeeper_id"),
            "pollution": ("actor_id", "provider_id"),
        }
        for table, roles in fixtures.items():
            with self.subTest(table=table):
                self.write(self.first / f"seed-1.{table}.csv", ("tick", *roles),
                           [(80, 3, 4), (81, 4, 3), (82, 4, 0)])
                self.write(self.second / f"seed-1.{table}.csv", ("tick", *roles), [])
                result = query(self.root, 200, 3, table)
                self.assertEqual(result["coverage"], "recorded")
                self.assertEqual([r["matched_as"] for r in result["records"]],
                                 [[role] for role in roles])

    def test_unified_missing_required_receipt_is_rejected(self):
        for table, roles in (("food-withdrawals", ("recipient_id", "provider_id")),
                             ("career-support", ("pixel_id", "storekeeper_id")),
                             ("pollution", ("actor_id", "provider_id"))):
            with self.subTest(table=table):
                self.hazard_profile("food_stock_evidence_version", "2")
                self.write(self.first / f"seed-1.{table}.csv", ("tick", *roles), [])
                with self.assertRaisesRegex(ValueError, "Missing required selected evidence"):
                    query(self.root, 200, 3, table)

    def test_polity_council_and_treatment_links_require_complete_evidence(self):
        fixtures = (
            ("polity-membership", "polity_membership_version", ("pixel_id",)),
            ("food-council", "food_council_version",
             ("chair_id", "last_worker_id", "last_work_chair_id")),
            ("water-treatment", "water_treatment_version", ("recipient_id", "provider_id")),
        )
        for table, policy, roles in fixtures:
            with self.subTest(table=table):
                self.hazard_profile(policy, "1")
                fields = ("tick", *roles)
                records = [(80 + i, *(3 if j == i else 4 for j in range(len(roles))))
                           for i in range(len(roles))]
                self.write(self.first / f"seed-1.{table}.csv", fields, records)
                with self.assertRaisesRegex(ValueError, "Missing required selected evidence"):
                    query(self.root, 200, 3, table)
                self.write(self.second / f"seed-1.{table}.csv", fields, [])
                result = query(self.root, 200, 3, table)
                self.assertEqual(result["coverage"], "recorded")
                self.assertEqual([r["matched_as"] for r in result["records"]],
                                 [[role] for role in roles])
                self.assertEqual(result["matched_rows"], len(roles))

    def test_unified_required_work_and_disease_tables_cannot_disappear(self):
        self.hazard_profile("food_stock_evidence_version", "2")
        for table in ("career-positions", "farm-work", "livestock-work", "food-work",
                      "technology-tool-work", "buildings", "building-samples",
                      "disease", "disease-rolls", "animal-harvests", "material-work",
                      "material-handoffs", "material-tools", "manure-work", "manure-drops",
                      "cordage-work", "clothing-work"):
            with self.subTest(table=table):
                with self.assertRaisesRegex(ValueError, "Missing required selected evidence"):
                    query(self.root, 200, 3, table)

    def test_individual_identity_rejects_invalid_names_and_parents(self):
        header = ("tick", "event", "pixel_id", "birth_tick", "death_cause",
                  "name_v1", "parent1", "parent2")
        for name, parents, message in (
                ("Wrong name #4", (1, 2), "Invalid Pixel identity"),
                ("Pixel #3", (0, 2), "Invalid mortal parent identity"),
                ("Pixel #3", (3, 2), "Invalid mortal parent identity"),
                ("Pixel #3", (4, 2), "Invalid mortal parent identity"),
                ("Pixel #3", ("-1", 2), "Invalid integer")):
            with self.subTest(name=name, parents=parents):
                self.write(self.first / "seed-1.pixels.csv", header,
                           [(5, "birth", 3, 5, 0, name, *parents)])
                with self.assertRaisesRegex(ValueError, message):
                    query(self.root, 200, 3)

    def test_genesis_identity_matches_actual_creation_contract(self):
        self.hazard_profile("genesis_policy_version", "1")
        header = ("tick", "event", "pixel_id", "birth_tick", "death_cause",
                  "name_v1", "parent1", "parent2", "genesis_generation_id",
                  "initial_age_years")
        for generation, age, parents, event in (
                (4, 18, (1, 2), "creation"),
                (1, 18, (1, 2), "creation"),
                ("-1", 18, (1, 2), "creation"),
                (3, 0, (1, 2), "creation"),
                (3, 18, (1, 1), "creation"),
                (0, 0, (1, 2), "birth")):
            with self.subTest(generation=generation, age=age, parents=parents, event=event):
                self.write(self.first / "seed-1.pixels.csv", header,
                           [(0, event, 3, 0, 0, "Pixel #3", *parents, generation, age)])
                with self.assertRaises(ValueError):
                    query(self.root, 200, 3)
        self.write(self.first / "seed-1.pixels.csv", header,
                   [(0, "creation", 3, 0, 0, "Pixel #3", 1, 2, 3, 18)])
        self.write(self.second / "seed-1.pixels.csv", header,
                   [(200, "sample", 3, 0, 0, "Pixel #3", 1, 2, 3, 18)])
        result = query(self.root, 200, 3)
        self.assertEqual(result["origin_event"], "creation")
        self.assertEqual(result["identity"]["genesis_generation_id"], "3")

    def test_invalid_history(self):
        with self.assertRaises(LookupError):
            query(self.root, 200, 99)
        with self.assertRaises(ValueError):
            query(self.root, 201, 3)
        self.people(self.second, [(170, "death", 3, 5, 2, 0),
                                  (180, "sample", 3, 5, 0, 10)])
        with self.assertRaises(ValueError):
            query(self.root, 200, 3)

    def hazard_profile(self, key=None, version="1"):
        for file in (self.root / "run.meta",
                     self.first / "segment.meta", self.second / "segment.meta"):
            data = meta(file)
            if key:
                data[key] = version
            self.metadata(file, data)

    def test_supported_hazard_deaths_keep_their_exact_causes(self):
        for flag, version, code, cause in (
                ("predator_runtime_version", "1", 7, "wildlife"),
                ("predator_runtime_version", "2", 7, "wildlife"),
                ("work_accident_version", "2", 8, "accident"),
                ("work_accident_version", "4", 8, "accident"),
                ("conflict_runtime_version", "1", 9, "violence"),
                ("conflict_runtime_version", "5", 9, "violence"),
                ("spectrum_impact_version", "8", 11, "disaster")):
            with self.subTest(flag=flag):
                self.hazard_profile(flag, version)
                self.people(self.second, [(100, "sample", 3, 5, 0, 80),
                                          (170, "death", 3, 5, code, 0)])
                result = query(self.root, 200, 3)
                self.assertEqual((result["death_tick"], result["death_cause"],
                                  result["death_cause_code"]), (170, cause, code))

    def test_active_hazard_tables_require_complete_segments_and_explicit_links(self):
        self.hazard_profile("conflict_runtime_version", "5")
        with self.assertRaisesRegex(ValueError, "Missing required selected evidence"):
            query(self.root, 200, 3, "conflicts")
        fields = ("tick", "actor_id", "other_id")
        self.write(self.first / "seed-1.conflicts.csv", fields, [(80, 3, 4), (90, 4, 3)])
        self.write(self.second / "seed-1.conflicts.csv", fields, [])
        result = query(self.root, 200, 3, "conflicts")
        self.assertEqual(result["coverage"], "recorded")
        self.assertEqual([row["matched_as"] for row in result["records"]], [["actor_id"], ["other_id"]])

    def test_physical_only_impact_cannot_claim_mortality(self):
        self.hazard_profile("spectrum_impact_version", "2")
        self.people(self.second, [(100, "sample", 3, 5, 0, 80), (170, "death", 3, 5, 11, 0)])
        with self.assertRaisesRegex(ValueError, "Invalid Pixel lifetime"):
            query(self.root, 200, 3)

    def test_inactive_and_unknown_hazard_causes_are_rejected(self):
        for code in (7, 8, 9, 10, 11, 99):
            with self.subTest(code=code):
                self.people(self.second, [(100, "sample", 3, 5, 0, 80),
                                          (170, "death", 3, 5, code, 0)])
                with self.assertRaisesRegex(ValueError, "Invalid Pixel lifetime"):
                    query(self.root, 200, 3)

    def test_same_size_receipt_change_is_rejected(self):
        path = self.first / "seed-1.research-rolls.csv"
        path.write_bytes(path.read_bytes().replace(b"594", b"595"))
        with self.assertRaisesRegex(ValueError, "checksum"):
            query(self.root, 200, 3, "research-rolls")

    def test_missing_declared_table_is_not_reported_as_unavailable(self):
        (self.first / "seed-1.research-rolls.csv").unlink()
        with self.assertRaisesRegex(ValueError, "missing"):
            query(self.root, 200, 3, "research-rolls")

    def test_unlisted_selected_table_is_not_read(self):
        (self.first / "seed-1.manure-drops.csv").write_text("tick,actor_id\n12,3\n")
        with self.assertRaisesRegex(ValueError, "unlisted"):
            query(self.root, 200, 3, "manure-drops")

    def test_expanded_manifest_remains_bounded(self):
        from observatory_segment_prefix import MAX_SEGMENT_FILES, verify_selected_files
        for index in range(64):
            self.write(self.first / f"receipt-{index}.csv", ("tick",), [])
        # Structural cap applies to the whole manifest even in a one-table query.
        self.assertEqual(query(self.root, 200, 3)["death_tick"], 170)
        data = meta(self.first / "segment.meta")
        data["file_count"] = str(MAX_SEGMENT_FILES + 1)
        with self.assertRaisesRegex(ValueError, "file manifest"):
            verify_selected_files(self.first, data, ())

    def test_missing_manifest_is_rejected(self):
        manifest = self.first / "segment.meta"
        self.metadata(manifest, {k: v for k, v in meta(manifest).items()
                                 if not k.startswith("file_")})
        with self.assertRaisesRegex(ValueError, "manifest"):
            query(self.root, 200, 3)

    def retired_fixture(self, living=0):
        from observatory_retired_history import HEADER, MAGIC as HISTORY_MAGIC, RECORD_SIZE, TAIL
        run = meta(self.root / "run.meta")
        run.update(schema="1", map_width="100", map_height="60",
                   active_capacity="4096", history_capacity="8192",
                   food_stock_evidence_version="1")
        self.metadata(self.root / "run.meta", run)
        folder = self.root / "checkpoint"
        folder.mkdir()
        record = bytearray(RECORD_SIZE)
        struct.pack_into("<Q", record, 0, 3)
        TAIL.pack_into(record, RECORD_SIZE-TAIL.size, 170, 2, 0, 0)
        header = HEADER.pack(HISTORY_MAGIC, 3, 30, 5202, 64, 123, 42, 0, 1)
        archive = folder / "lab-history-0.pglh"
        def archive_payload():
            data = header + record
            return data + struct.pack("<I", zlib.crc32(data))
        archive.write_bytes(archive_payload())
        # A record published just ahead of the checkpoint is not committed.
        (folder / "lab-history-1.pglh").write_bytes(b"uncommitted")
        base = BASE.pack(MAGIC, 5, 2, 100, 60, 4096, 8192, 8, 42, 200, 43200, 123)
        history = HISTORY.pack(1, 1, fnv1a(record), 4 + living, living, 0)
        wire = base + history + struct.pack("<11Q", 0, 1, *([0]*9))
        wire += struct.pack("<8I", *([1]*8)) + bytes(8)
        (folder / "full-world.pglf").write_bytes(wire + struct.pack("<I", zlib.crc32(wire)))
        return archive, record, archive_payload

    def test_authenticated_view_from_committed_archive(self):
        import subprocess
        import sys
        from uuid import UUID
        from observatory_authenticated_history import capture, verify_page
        from observatory_pixel_timeline import SOURCES
        from audit_material_tools import FIELDS as TOOL_FIELDS
        from observatory_segment_prefix import UNIFIED_REQUIRED
        archive, _, _ = self.retired_fixture(living=1)
        # The unified producer declares all required streams even in a
        # controlled world without those events.
        extra = {
            "buildings": ("event_kind",),
            "career-support": ("event",),
            "clothing-work": ("personal_made", "recipient_received"),
            "disease": ("event",),
            "disaster": ("protected",),
            "farm-work": (),
            "events": ("event_kind", "technology"),
            "research-rolls": ("pixel_id", "event_kind", "technology", "community_id", "work", "drawn", "admitted"),
            "material-handoffs": ("destination", "goal"),
            "material-tools": tuple(k for k in TOOL_FIELDS if k not in ("tick", "actor_id")),
        }
        for start, end, folder in ((0, 100, self.first), (100, 200, self.second)):
            for source in UNIFIED_REQUIRED.intersection(SOURCES):
                if source == "pixels":
                    continue
                if source == "polity-membership":
                    self.polity(folder, [(start, "boundary", []), (end, "boundary", [])])
                    continue
                links = ("actor_id",) if source == "farm-work" else SOURCES[source]
                self.write(folder / f"seed-1.{source}.csv", ("tick", *links, *extra.get(source, ())), [])
        from audit_food_barter import AUTHORITY, FIELDS
        # A real-schema, conserved receipt fixture; not a simulated trade log.
        # Both participant pages must use the same owner identity even when
        # the buyer is also a council chair and the seller later dies.
        self.people(self.first, [(5, "birth", 3, 5, 0, 100),
                                 (6, "birth", 4, 6, 0, 100),
                                 (100, "sample", 3, 5, 0, 80),
                                 (100, "sample", 4, 6, 0, 90)])
        self.people(self.second, [(100, "sample", 3, 5, 0, 80),
                                  (100, "sample", 4, 6, 0, 90),
                                  (170, "death", 3, 5, 2, 0),
                                  (200, "sample", 4, 6, 0, 90)])
        header = ("tick", "actor_id", "learner_id", "task", "community_id", "tile",
                  "food_before", "food_after", "water_before", "water_after",
                  "stage_before", "stage_after", *FIELDS, *AUTHORITY)
        trade = (80, 3, 7, "distribute", 1, 101, 40, 36, 3, 7, 2, 2,
                 4, 2, 102, 30, 34, 50, 46, 4, 1, 2, 5, 4)
        self.write(self.first / "seed-1.farm-work.csv", header, [trade])
        self.write(self.first / "seed-1.clothing-work.csv",
                   ("tick", "actor_id", "recipient_id", "personal_made", "recipient_received"),
                   [(80, 3, 4, 1, 1)])
        from observatory_teaching import EVENT_FIELDS, RECEIPT_FIELDS
        self.write(self.first / "seed-1.research-rolls.csv", RECEIPT_FIELDS,
                   [(90, 3, 5, 2, 4, 1, 0, 0, 0)])
        self.write(self.first / "seed-1.events.csv", EVENT_FIELDS,
                   [(90, 3, 5, 2), (90, 4, 3, 1)])
        earlier = query(self.root, 100, 3, "timeline")
        earlier_trade = next(r for r in earlier["records"] if r["source_table"] == "farm-work")
        self.assertEqual(earlier_trade["event_ref"], "food-barter:80")
        key = bytes(range(32))
        keyfile = self.root / "key"
        keyfile.write_bytes(key)
        keyfile.chmod(0o600)
        world = UUID("11111111-1111-4111-8111-111111111111")
        digest = int(committed_checkpoint(self.root, final_digest=True)["digest"])
        sender = [sys.executable, str(Path(__file__).with_name("observatory_authenticated_history.py")),
                  "capture", str(self.root), "--world-id", str(world), "--pixel-id", "3",
                  "--key-file", str(keyfile)]
        envelope = subprocess.run(sender, capture_output=True, check=True).stdout
        # Reopening the committed files in a new process is deterministic.
        self.assertEqual(subprocess.run(sender, capture_output=True, check=True).stdout, envelope)
        self.assertNotIn(b"accepted_seed", envelope)
        self.assertNotIn(str(self.root).encode(), envelope)
        # Independent viewer process has no simulation directory argument.
        cmd = [sys.executable, str(Path(__file__).with_name("observatory_authenticated_history.py")),
               "view", "--world-id", str(world), "--pixel-id", "3",
               "--through", "200", "--checkpoint-digest", str(digest), "--key-file", str(keyfile)]
        valid = subprocess.run(cmd, input=envelope, capture_output=True, check=True)
        self.assertIn(b"verified against the committed disk archive", valid.stdout)
        self.assertIn(b"dehydration", valid.stdout)
        self.assertIn(b"food-barter:80", valid.stdout)
        first_page = verify_page(envelope, key, world, 3, 200, digest, 0, 100)
        second_page = verify_page(capture(self.root, world, 4, 0, 100, key),
                                  key, world, 4, 200, digest, 0, 100)
        trades = []
        for page in (first_page, second_page):
            same_tick = [r for r in page["records"] if r["row"]["tick"] == "80"]
            self.assertEqual(len(same_tick), 2)
            self.assertEqual(len({r["receipt_ref"] for r in same_tick}), 2)
            trades.append(next(r for r in same_tick if r["source_table"] == "farm-work"))
        transfer = [[r for r in page["records"] if r.get("event_ref") == "teaching:90:3:2"]
                    for page in (first_page, second_page)]
        self.assertEqual([len(r) for r in transfer], [1, 1])
        self.assertEqual(transfer[0][0]["matched_as"], ["pixel_id"])
        self.assertEqual(transfer[1][0]["matched_as"], ["teacher_id"])
        self.assertEqual(transfer[0][0]["evidence_refs"], transfer[1][0]["evidence_refs"])
        self.assertFalse(any(r["source_table"] == "events" and r["row"]["event_kind"] == "5"
                             for r in first_page["records"]))
        self.assertTrue(any(r["source_table"] == "events" and r["row"]["event_kind"] == "3"
                            for r in second_page["records"]))
        self.assertEqual(trades[0]["event_ref"], trades[1]["event_ref"])
        self.assertEqual(trades[0]["receipt_ref"], trades[1]["receipt_ref"])
        self.assertEqual(trades[0]["row"], trades[1]["row"])
        self.assertEqual(trades[0]["matched_as"], ["actor_id"])
        self.assertEqual(trades[1]["matched_as"], ["barter_partner_id", "trade_destination_chair"])
        self.assertTrue(first_page["retired_death_verified"])
        # Pagination must not introduce a second identity.
        trade_offset = first_page["records"].index(trades[0])
        bounded = verify_page(capture(self.root, world, 3, trade_offset, 1, key),
                              key, world, 3, 200, digest, trade_offset, 1)
        self.assertEqual(bounded["records"], [trades[0]])
        # Reject a replay at a restart boundary even outside the requested time range.
        origin = (100, *trade[1:])
        self.write(self.second / "seed-1.farm-work.csv", header, [origin])
        with self.assertRaisesRegex(ValueError, "Duplicate or replayed barter"):
            query(self.root, 200, 4, "timeline", start_tick=110)
        self.write(self.second / "seed-1.farm-work.csv", header, [])
        self.write(self.first / "seed-1.farm-work.csv", header, [trade, trade])
        with self.assertRaisesRegex(ValueError, "Duplicate or replayed barter"):
            capture(self.root, world, 3, 0, 100, key)
        self.write(self.first / "seed-1.farm-work.csv", header, [trade])
        for bad in (envelope.replace(b"dehydration", b"xehydration", 1), envelope[1:]):
            rejected = subprocess.run(cmd, input=bad, capture_output=True)
            self.assertEqual(rejected.returncode, 1)
            self.assertEqual(rejected.stdout, b"")
        for args in ((world, 3, 199, digest, 0, 100), (world, 3, 200, digest ^ 1, 0, 100),
                     (world, 4, 200, digest, 0, 100), (world, 3, 200, digest, 1, 100),
                     (UUID(int=2), 3, 200, digest, 0, 100)):
            with self.assertRaisesRegex(ValueError, "does not match"):
                verify_page(envelope, key, *args)
        with self.assertRaisesRegex(ValueError, "authentication failed"):
            verify_page(envelope, b"z"*32, world, 3, 200, digest, 0, 100)
        self.write(self.first / "seed-1.events.csv", EVENT_FIELDS, [(90, 4, 3, 1)])
        with self.assertRaisesRegex(ValueError, "Missing teaching receipt or announcement"):
            capture(self.root, world, 3, 0, 100, key)
        self.write(self.first / "seed-1.events.csv", EVENT_FIELDS,
                   [(90, 3, 5, 2), (90, 4, 3, 1)])
        archive.unlink()
        with self.assertRaises(FileNotFoundError):
            capture(self.root, world, 3, 0, 100, key)

    def test_live_view_crosschecks_retired_death_against_committed_prefix(self):
        from observatory_local_browser import route
        archive, record, archive_payload = self.retired_fixture()
        result = live_pixel(self.root, 3)
        self.assertTrue(result["retired_death_verified"])
        page = route(self.root, "11111111-1111-4111-8111-111111111111", "/pixel?id=3")
        self.assertIn("verified against the committed disk archive", page)
        # A historical page must not claim a death that had not happened yet.
        page = route(self.root, "11111111-1111-4111-8111-111111111111",
                     "/pixel?id=3&through=100")
        self.assertNotIn("verified against the committed disk archive", page)
        self.people(self.second, [(100, "sample", 3, 5, 0, 80),
                                  (170, "death", 3, 5, 1, 0)])
        with self.assertRaisesRegex(ValueError, "Timeline death"):
            live_pixel(self.root, 3)
        record[8] ^= 1
        archive.write_bytes(archive_payload())
        with self.assertRaisesRegex(ValueError, "checkpoint prefix"):
            live_pixel(self.root, 3)
        archive.unlink()
        with self.assertRaises(FileNotFoundError):
            live_pixel(self.root, 3)

    def test_live_checkpoint_pins_committed_prefix_and_rejects_corruption(self):
        # Wire fixture only. The real writer is exercised by the resume script.
        data = meta(self.root / "run.meta")
        data.update(schema="1", map_width="100", map_height="60",
                    active_capacity="4096", history_capacity="8192")
        self.metadata(self.root / "run.meta", data)
        folder = self.root / "checkpoint"
        folder.mkdir()
        path = folder / "full-world.pglf"
        base = BASE.pack(MAGIC, 5, 2, 100, 60, 4096, 8192, 8,
                         42, 200, 43200, 123)
        history = HISTORY.pack(1, 0, 0, 4, 0, 1)
        wire = base + history + bytes(88) + struct.pack("<8I", *([1] * 8)) + bytes(8)
        path.write_bytes(wire + struct.pack("<I", zlib.crc32(wire)))
        self.segment(200, 300)
        result = live_pixel(self.root, 3)
        self.assertEqual(result["checkpoint_tick"], 200)
        self.assertEqual(result["death_tick"], 170)
        self.assertEqual(result["checkpoint_envelope"]["scope"],
                         "published_archive_envelope_crc_not_semantic_restore")
        # Bind the final runner digest, not just the envelope checksum.
        self.assertEqual(fnv1a(b"hello"), 11831194018420276491)
        self.assertEqual(committed_checkpoint(self.root, final_digest=True)["digest"],
                         str(fnv1a(path.read_bytes())))
        from observatory_evidence import DEATH_CAUSES
        fields = FIELDS + tuple(DEATH_CAUSES.values())
        stats = dict.fromkeys(fields, 0)
        stats.update(requested_seed=1, accepted_seed=42, cadence=43200,
                     rules_id=2, living=2, peak=3, births=1, deaths=1, dehydration=1)
        self.write(self.second / "seed-1.years.csv", ("tick", *fields),
                   [(200, *(stats[k] for k in fields))])
        self.assertEqual(live_world(self.root)["metrics"]["deaths"], "1")
        stats["living"] = 3
        self.write(self.second / "seed-1.years.csv", ("tick", *fields),
                   [(200, *(stats[k] for k in fields))])
        with self.assertRaisesRegex(ValueError, "census"):
            live_world(self.root)
        damaged = bytearray(path.read_bytes())
        damaged[-5] ^= 1
        path.write_bytes(damaged)
        with self.assertRaisesRegex(ValueError, "CRC"):
            live_pixel(self.root, 3)
        foreign = BASE.pack(MAGIC, 5, 2, 100, 60, 4096, 8192, 8,
                            43, 200, 43200, 123) + wire[BASE.size:]
        path.write_bytes(foreign + struct.pack("<I", zlib.crc32(foreign)))
        with self.assertRaisesRegex(ValueError, "identity"):
            live_pixel(self.root, 3)

    def test_current_map_rejects_missing_and_duplicate_live_samples(self):
        from observatory_live_map import live_map, PIXEL_FIELDS, SITE_FIELDS

        data = meta(self.root / "run.meta")
        data.update(schema="1", map_width="100", map_height="60",
                    active_capacity="4096", history_capacity="8192")
        self.metadata(self.root / "run.meta", data)
        folder = self.root / "checkpoint"
        folder.mkdir()
        base = BASE.pack(MAGIC, 5, 2, 100, 60, 4096, 8192, 8,
                         42, 200, 43200, 123)
        history = HISTORY.pack(1, 0, 0, 4, 1, 0)
        wire = base + history + bytes(88) + struct.pack("<8I", *([1] * 8)) + bytes(8)
        (folder / "full-world.pglf").write_bytes(wire + struct.pack("<I", zlib.crc32(wire)))
        people = [(200, "sample", n, f"Pixel #{n}", 0, n, 0, 100, 0)
                  for n in (1, 2, 3)]
        path = self.second / "seed-1.pixels.csv"
        self.write(path, PIXEL_FIELDS, people)
        self.write(self.second / "seed-1.building-samples.csv", SITE_FIELDS,
                   [(200, 100, "Shelter", 1, 10, 10, 0, 100, 150, 150,
                     "complete", 40, 40, "", 3, 90, 1, 2)])
        self.write(self.second / "seed-1.building-counts.csv", ("tick", "site_count"), [(200, 1)])
        result = live_map(self.root)
        self.assertEqual(len(result["pixels"]), 3)
        self.assertEqual(result["buildings"][0]["manager_id"], "3")
        self.assertIsNone(result["terrain"])
        self.write(path, PIXEL_FIELDS, people[:-1])
        with self.assertRaisesRegex(ValueError, "census"):
            live_map(self.root)
        self.write(path, PIXEL_FIELDS, people + [people[-1]])
        with self.assertRaisesRegex(ValueError, "duplicate"):
            live_map(self.root)

    def test_shared_status_and_terrain_projection(self):
        from observatory_live_map import current_pixels, terrain_cells, PIXEL_FIELDS, STATUS_FIELDS
        checkpoint = dict(tick=200, living_mortals=0, next_pixel_id="3",
                          map_width=2, map_height=1)
        p = self.second / "seed-1.pixels.csv"
        self.write(p, PIXEL_FIELDS + STATUS_FIELDS,
                   [(200, "sample", 1, "Pixel #1", 0, 0, 0, 100, 0, "Healthy", 13931, 0),
                    (200, "sample", 2, "Pixel #2", 0, 1, 0, 20, 0, "Critical", 63814, 32)])
        people = current_pixels(p, checkpoint, status=True)
        self.assertEqual(people["2"]["condition_flags"], 32)
        land = self.second / "seed-1.land.csv"
        fields = ("x", "y", "elevation", "moisture", "biome", "surface", "water_body_id")
        self.write(land, fields, [(0, 0, 90, 90, 0, 0, 0), (1, 0, 80, 90, 0, 3, 1)])
        self.assertEqual(terrain_cells(land, checkpoint)[1]["surface"], "ocean")
        self.write(land, fields, [(0, 0, 90, 90, 0, 0, 0)])
        with self.assertRaisesRegex(ValueError, "Incomplete terrain"):
            terrain_cells(land, checkpoint)

    def test_full_receipt_gate_rejects_missing_or_modified_producers(self):
        from observatory_segment_prefix import committed_prefix, UNIFIED_FULL_REQUIRED

        self.hazard_profile("food_stock_evidence_version", "2")
        self.hazard_profile("parenthood_policy_version", "1")
        tables = UNIFIED_FULL_REQUIRED | {"personality-events"}
        for folder in (self.first, self.second):
            for table in sorted(tables):
                path = folder / f"seed-1.{table}.csv"
                if not path.exists():
                    self.write(path, ("tick", "actor_id"), [])
        _, segments = committed_prefix(self.root, 200, verify_all=True)
        self.assertEqual(len(segments), 2)
        # A same-length edit in an aggregate not requested by Pixel lookup
        # is nevertheless rejected by the complete qualification gate.
        path = self.first / "seed-1.food-stocks.csv"
        path.write_bytes(path.read_bytes().replace(b"actor_id", b"other_id"))
        with self.assertRaisesRegex(ValueError, "checksum"):
            committed_prefix(self.root, 200, verify_all=True)
        self.write(path, ("tick", "actor_id"), [])
        # Even a rewritten manifest cannot hide a required producer.
        path.unlink()
        self.write(self.first / "seed-1.research.csv", ("tick",), [])
        with self.assertRaisesRegex(ValueError, "Missing required selected evidence"):
            committed_prefix(self.root, 200, verify_all=True)
        self.write(path, ("tick", "actor_id"), [])
        (self.first / "unlisted.csv").write_text("tick\n")
        with self.assertRaisesRegex(ValueError, "unlisted"):
            committed_prefix(self.root, 200, verify_all=True)

    def test_uncommitted_future_excluded(self):
        self.segment(200, 300)
        self.assertEqual(query(self.root, 200, 3)["matched_rows"], 4)


if __name__ == "__main__":
    unittest.main()
