"""Read-only chronology of evaluated annual events, not inferred disasters."""
import csv

from observatory_evidence import rows, uint
from observatory_folklore import story

LEGACY = ("year", "tick", "event", "roll", "faces", "headline",
          "selected_candidate", "enabled", "duration_years", "expires_tick")
SPECTRUM = ("year", "tick", "face", "title", "band", "conditional_face",
            "severity", "family", "status", "effect_policy_version",
            "duration_years", "expires_tick")


def band(face):
    if face <= 10:
        return "catastrophic"
    if face <= 100:
        return "adverse"
    if face <= 900:
        return "neutral"
    if face <= 989:
        return "favorable"
    return "extraordinary"


def read_world_events(path, world_id, final_tick, ticks_per_year):
    # Missing evidence is not proof that nothing happened.
    if not path.exists():
        return None
    if ticks_per_year <= 0:
        raise ValueError("Invalid world calendar")
    with path.open(encoding="utf-8", newline="") as source:
        header = next(csv.reader(source), [])
    legacy = set(LEGACY) <= set(header)
    spectrum = set(SPECTRUM) <= set(header)
    if legacy == spectrum:
        raise ValueError("Unknown or ambiguous annual event schema")
    events = []
    for row in rows(path, LEGACY if legacy else SPECTRUM):
        tick = uint(row["tick"], "event tick")
        year = uint(row["year"], "event year")
        face = uint(row["roll" if legacy else "face"], "event face", 1000)
        duration = uint(row["duration_years"], "duration")
        expiry = uint(row["expires_tick"], "expiry")
        if (not tick or tick > final_tick or year != (tick - 1) // ticks_per_year + 1
                or year != len(events) + 1 or not face
                or expiry != (tick + duration * ticks_per_year if duration else 0)):
            raise ValueError("Invalid annual event chronology")
        if legacy:
            enabled = uint(row["enabled"], "enabled", 1)
            if uint(row["faces"], "faces") != 1000:
                raise ValueError("Invalid legacy die")
            details = {"title": row["headline"], "selected_candidate": row["selected_candidate"],
                       "effective_event": row["event"], "enabled": bool(enabled),
                       "status": "enabled_catalog_entry" if enabled else "disabled_candidate",
                       "band": None, "conditional_face": None}
        else:
            conditional = uint(row["conditional_face"], "conditional face", 1000)
            severity = uint(row["severity"], "severity", 10)
            family = uint(row["family"], "family", 16)
            version = uint(row["effect_policy_version"], "effect policy version")
            status = row["status"]
            if version in (4, 5, 6, 7, 8, 9):
                special = face <= 100 or face >= 901
                severity_face = uint(row.get("severity_face"), "catastrophic severity die", 10)
                catastrophe = face <= 10
                if (not 1 <= severity_face <= 10 if catastrophe and conditional == 10 else severity_face != 0):
                    raise ValueError("Invalid catastrophic activation/severity gate")
                expected_severity = severity_face if catastrophe else conditional
                expected_family = (face if face <= 10 else 11 if face <= 100 else
                                   12 if face <= 900 else 13 if face <= 989 else
                                   14 if face < 1000 else 16 if conditional == 10 else 15)
                allowed = ("reserved_no_effect",)
                if catastrophe and conditional != 10:
                    allowed = ("catastrophic_show",)
                elif face == 1:
                    allowed = ("mapped_disaster",) if severity == 10 else ("mapped_stock",)
                elif version in (7, 8, 9) and face == 8:
                    allowed = ("mapped_stock",)
                elif version in (8, 9) and face == 10:
                    allowed = ("mapped_collapse",)
                elif version in (6, 7, 8, 9) and face in (4, 5):
                    allowed = ("mapped_disease",)
                elif face in (2, 6, 7, 9, 993, 997):
                    allowed = ("mapped_rate",)
                elif version in (5, 6, 7, 8, 9) and (face in range(19, 95, 15) or face == 990):
                    allowed = ("mapped_rate",)
                elif version == 9 and face in range(18, 94, 15):
                    allowed = ("mapped_rate",)
                elif 11 <= face <= 100 or 901 <= face <= 989:
                    allowed = ("reserved_no_effect", "mapped_rate")
                elif not special:
                    allowed = ("neutral",)
                if (row["band"] != band(face) or family != expected_family or
                        (not 1 <= conditional <= 10 if special else conditional != 0) or
                        severity != expected_severity or status not in allowed or
                        duration != (1 if status in ("mapped_rate", "mapped_collapse") else 0)):
                    raise ValueError("Invalid D10 spectrum event")
            else:
                if (row["band"] != band(face) or bool(conditional) != (face <= 10 or face == 1000)
                        or status not in ("reserved_no_effect", "neutral", "mapped_rate", "mapped_stock", "mapped_disaster")
                        or not version or not family
                        or (face <= 10 and (severity != (3 if conditional <= 10 else
                                                          2 if conditional <= 100 else 1)
                                            or status not in (("reserved_no_effect", "mapped_stock")
                                                              if face == 1 and severity in (1, 2) and family == 1
                                                              else ("reserved_no_effect", "mapped_disaster")
                                                              if face == 1 and severity == 3 and family == 1
                                                              else ("reserved_no_effect", "mapped_rate")
                                                              if version == 3 and face in (2, 6, 7, 9) and family == face
                                                              else ("reserved_no_effect",))))
                        or (face > 10 and (severity != 0 or status in ("mapped_stock", "mapped_disaster")))
                        or (face <= 10 and status == "mapped_rate" and duration != 1)):
                    raise ValueError("Invalid spectrum event")
            details = {"title": row["title"], "selected_candidate": None,
                       "effective_event": None, "enabled": None, "status": status,
                       "band": row["band"], "conditional_face": conditional or None,
                       "severity": severity, "family": family, "effect_policy_version": version}
            if version in (4, 5, 6, 7, 8, 9):
                details["severity_face"] = severity_face or None
                details["activation_face"] = conditional if catastrophe else None
        if not details["title"] or (legacy and not all(
                details[key] for key in ("selected_candidate", "effective_event"))):
            raise ValueError("Missing event identity")
        # Fictional flavor is separate from factual event evidence.
        # Legacy, adverse, favorable and reserved events get no story.
        if (spectrum and details["band"] == "neutral"
                and details["status"] == "neutral" and not duration):
            details["folklore"] = story(world_id, year, face)
        events.append({"event_id": f"{world_id}:annual:{year}", "year": year,
                       "tick": tick, "face": face, "duration_years": duration,
                       "expires_tick": expiry or None, **details,
                       "casualties": None, "survivors": None, "affected_tiles": None})
    # The current partial year may not yet have reached its scheduled event.
    complete_years = final_tick // ticks_per_year
    if not complete_years <= len(events) <= (final_tick + ticks_per_year - 1) // ticks_per_year:
        raise ValueError("Missing annual event evidence")
    return events
