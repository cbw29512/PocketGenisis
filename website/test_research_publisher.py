import unittest
import tempfile
import csv
import json
from pathlib import Path
from website.research_records import ATTRS, TRAITS, REVISION, project
from website.research_publisher import Reader, encode


def person(ident, tick, event, born=0, cause=0):
    row = dict(pixel_id=str(ident), birth_tick=str(born), tick=str(tick),
               death_cause=str(cause), event=event, name_v1=f"Pixel #{ident}",
               parent1="1" if ident>2 else "0", parent2="2" if ident>2 else "0",
               guardian="0", action="0", purpose="0", health="100" if not cause else "0",
               hunger="0", thirst="0", fatigue="0", childhood_meals="1024",
               physical_age_percent="25" if ident>2 else "100",
               perception_age_percent="25" if ident>2 else "100",
               intelligence_age_percent="25" if ident>2 else "100")
    row.update({k:"60" for k in ATTRS + TRAITS})
    row.update({"parent_"+k:"-2" for k in ATTRS})
    return row


def write(path, rows):
    with path.open("w", newline="") as stream:
        w = csv.DictWriter(stream, fieldnames=list(rows[0]))
        w.writeheader()
        w.writerows(rows)


class ResearchTests(unittest.TestCase):
    def test_exact_attributes(self):
        p = project(person(3, 100, "birth", 100))
        self.assertEqual(p["name"], "Pixel")
        self.assertEqual(p["attributes"]["endurance"], {"birth_score":60,"effective_score":14})
        self.assertEqual(p["parents"], ["1","2"])
        self.assertEqual(p["personality"]["curiosity"],60)

    def test_incremental_alignment(self):
        with tempfile.TemporaryDirectory() as root:
            folder = Path(root) / ("a"*32)
            folder.mkdir()
            (folder/"manifest.json").write_text(json.dumps(dict(
                run_id=folder.name, sites=["natural"], source_revision=REVISION,
                profile="annual-senescence-expanded", target_ticks=43200000,
                ticks_per_year=43200)))
            stem=folder/"seed-43-natural"
            write(stem.with_suffix(".csv"), [dict(
                requested_seed=43,tick=3600,status="sample",living=3,births=2,
                deaths=1,infants=1,children=0,adolescents=0,adults=0,elders=0,
                pregnancies=0,discoveries=1)])
            write(stem.with_suffix(".pixels.csv"), [
                person(3,100,"birth",100),person(4,200,"death",200,4),
                person(1,3600,"sample"),person(2,3600,"sample")])
            write(stem.with_suffix(".events.csv"), [dict(
                tick=10,event_kind=3,technology=0,pixel_id=1,technology_name="Fire")])
            reader=Reader(folder,43)
            self.assertIsNone(reader.poll())
            row=person(3,3600,"sample",100)
            with stem.with_suffix(".pixels.csv").open("a",newline="") as stream:
                csv.DictWriter(stream,fieldnames=list(row)).writerow(row)
            data=reader.poll()
            self.assertEqual(len(data["people"]),4)
            self.assertEqual(sum(p["alive"] for p in data["people"]),3)
            self.assertEqual(len(data["events"]),4)
            self.assertEqual(data["people"][3]["death_cause"],"Fatal birth")
            self.assertEqual(encode(data),encode(reader.poll()))
            self.assertEqual(encode(data),encode(Reader(folder,43).poll()))


if __name__ == "__main__":
    unittest.main()
