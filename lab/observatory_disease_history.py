"""Bounded unified disease history for one Pixel, retaining real episode identity.

Reuse independent replay laws; retain only the target's active strains and
terminal receipt, never a lifetime list. Legacy callers don't infer identity.
"""
from disease_episode_replay import INTERVAL, RULES, MAGNITUDE_FIELDS, severity_face, pulse_damage
from observatory_evidence import rows, uint, pixel_id


def disease_stream(path, start, end, target, lower, upper, life, state, seed, version):
    fields = ("tick", "pixel_id", "strain", "event", "health", "immunity_pulses",
              "infectious_contacts", *MAGNITUDE_FIELDS)
    if version == "3":
        fields += ("candidate_illness", "candidate_resistance")
    born = int(life["identity"]["birth_tick"])
    death = life["death_tick"]
    active = state["active"]
    for ordinal, row in enumerate(rows(path, fields), 1):
        tick = uint(row["tick"], "disease tick")
        if not start < tick <= end or tick % INTERVAL:
            raise ValueError("Invalid unified disease chronology")
        if pixel_id(row["pixel_id"]) != target:
            continue
        if tick < born or (death is not None and tick > death):
            raise ValueError("Disease receipt outside Pixel lifetime")
        kind = row["event"]
        strain = uint(row["strain"], "disease strain", len(RULES)-1)
        health = uint(row["health"], "disease health", 100)
        held = uint(row["immunity_pulses"], "disease immunity", RULES[strain][1])
        contacts = uint(row["infectious_contacts"], "disease contacts")
        onset, level, before, hunger, thirst = (uint(row[k], k, limit) for k, limit in
            zip(MAGNITUDE_FIELDS, ((1 << 64)-1, 10, 100, 100, 100)))
        ref = f"disease:{start}:row:{ordinal}"
        if state["fatal"]:
            if kind == "annual_candidate" and tick == death and not health:
                continue  # Later annual cohort records the dead slot, not a new event.
            raise ValueError("Disease receipt follows fatal illness")
        if kind == "annual_candidate" and version == "3":
            continue  # A roster sample, not a meaningful event.
        entry = active.get(strain)
        if kind in ("introduction", "transmission"):
            if (entry is not None or onset != tick or not health or held or before or hunger or thirst
                    or (contacts > 0) != (kind == "transmission")
                    or level != severity_face(seed, int(target), strain, tick)):
                raise ValueError("Invalid disease onset identity")
            entry = active[strain] = dict(onset=tick, level=level, last=tick, ref=ref, terminal=None)
            evidence = [ref]
        elif kind == "damage":
            if (entry is None or entry["terminal"] or onset != entry["onset"] or level != entry["level"]
                    or tick != entry["last"]+INTERVAL or tick > onset+RULES[strain][0]*INTERVAL
                    or not before or held or contacts
                    or health != max(0, before-pulse_damage(strain, level, hunger, thirst))):
                raise ValueError("Disease pulse lacks matching active episode")
            entry["last"] = tick
            if not health or tick == onset+RULES[strain][0]*INTERVAL:
                entry["terminal"] = ("fatal" if not health else "recovery", health, ref)
            continue
        elif kind in ("fatal", "recovery"):
            if (entry is None or not entry["terminal"] or entry["last"] != tick
                    or entry["terminal"][:2] != (kind, health) or contacts
                    or any((onset, level, before, hunger, thirst))):
                raise ValueError("Disease outcome lacks matching terminal pulse")
            if kind == "fatal":
                if death != tick or life["death_cause_code"] != 5 or held:
                    raise ValueError("Fatal illness disagrees with actual death")
                state["fatal"] = True
            evidence = [entry["ref"], entry["terminal"][2], ref]
            if kind == "fatal":
                if not life.get("death_receipt_ref"):
                    raise ValueError("Missing disease death receipt locator")
                evidence.append(life["death_receipt_ref"])
            del active[strain]
        elif kind == "immunity_expired":
            if entry is not None or held or not health or contacts or any((onset, level, before, hunger, thirst)):
                raise ValueError("Invalid immunity expiry receipt")
            continue  # Not a new morbidity event.
        else:
            raise ValueError("Unknown unified disease event")
        if lower <= tick <= upper:
            episode = f"illness:{target}:{strain}:{entry['onset']}"
            yield tick, "disease", ordinal, dict(source_table="disease", source_row=ordinal,
                segment_start_tick=start, matched_as=["pixel_id"], row=row, receipt_ref=ref,
                episode_ref=episode, event_ref=f"{episode}:{kind}", evidence_refs=evidence)
    # Validate even prefix records outside the page. A non-disease death may
    # precede its next scheduled pulse; the mortality receipt closes history.
    for entry in active.values():
        if entry["terminal"] or (entry["last"]+INTERVAL <= end and
                (death is None or entry["last"]+INTERVAL < death)):
            raise ValueError("Incomplete disease episode prefix")
    if death is not None and death <= end and life["death_cause_code"] == 5 and not state["fatal"]:
        raise ValueError("Disease death has no admitted fatal episode")
