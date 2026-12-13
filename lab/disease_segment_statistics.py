"""Summarize recorded disease opportunities, not inferred infections."""
from collections import Counter, defaultdict

from observatory_evidence import rows, uint

KINDS = ("introduction_gate", "introduction_exposure", "contact_exposure", "recovery_immunity")
EVENTS = ("introduction", "transmission", "recovery", "fatal", "immunity_expired")


def summarize(segments, prefix, disease_deaths, info=None, expected_fatalities=None):
    info = info or {}
    evidence_version = info.get("disease_roll_evidence_version")
    if evidence_version not in (None, "2", "3", "4"):
        raise ValueError("Unsupported disease roll evidence version")
    strict = evidence_version in ("2", "3", "4")
    treated = evidence_version in ("3", "4")
    polluted = evidence_version == "4"
    if polluted != (info.get("pollution_exposure_version") in ("1", "2", "3")):
        raise ValueError("Pollution exposure policy identity mismatch")
    ledger_version = info.get("pollution_ledger_evidence_version")
    if ledger_version not in (None, "1", "2", "3", "4", "5") or (ledger_version and not polluted) or (
            ledger_version in ("2", "3", "4", "5") and (("3" if ledger_version in ("4", "5") else ledger_version) != info.get("pollution_exposure_version"))) or (
            info.get("pollution_exposure_version") in ("2", "3") and
            ("3" if ledger_version in ("4", "5") else ledger_version) != info.get("pollution_exposure_version")):
        raise ValueError("Unsupported spatial pollution evidence")
    treatment_version = info.get("water_treatment_version")
    if treated != (treatment_version in ("1", "2")) or (treatment_version == "2" and
            (not polluted or info.get("ordinary_technology_modifier_version") != "2")):
        raise ValueError("Water treatment policy identity mismatch")
    prevention_per_level = 100 if treatment_version == "2" else 10
    spatial = None
    if ledger_version:
        from audit_pollution import PollutionReplay
        spatial = PollutionReplay(int(info["map_width"])*int(info["map_height"]), ledger_version, prevention_per_level, int(info["map_width"]))
    kinds = KINDS + (("pollution_exposure",) if polluted else ())
    pollution_fields = ("water_tile", "organic_burden", "water_before", "water_after", "resistance")
    continuous = ledger_version in ("3", "4", "5")
    if continuous:
        pollution_fields += ("water_source_tick",)
    polluted_draws = set()
    episode_version = info.get("disease_episode_version")
    if episode_version not in (None, "1", "2", "3") or (episode_version and not continuous):
        raise ValueError("Unsupported disease episode policy")
    episodes = None
    if episode_version:
        from disease_episode_replay import EpisodeReplay
        episodes = EpisodeReplay(episode_version, uint(info["accepted_seed"], "seed", (1 << 64)-1) if episode_version in ("2", "3") else None)
    event_kinds = EVENTS + (("damage",) if episode_version in ("2", "3") else ()) + (
        ("annual_candidate",) if episode_version == "3" else ())
    annual = info.get("spectrum_rate_policy_version") in ("6", "7", "8", "9")
    if annual:
        if episode_version not in ("2", "3") or not polluted:
            raise ValueError("Annual disease owner requires unified episode evidence")
        kinds += ("annual_exposure",)
        from audit_spectrum_prefix import proposal
        seed = uint(info["accepted_seed"], "seed", (1 << 64)-1)
    annual_draws = set()
    annual_tick = 0
    prevention = Counter()
    gate_faces = uint(info.get("disease_introduction_winning_faces", "5"),
                      "configured gate faces", 10000)
    gate_interval = uint(info.get("disease_introduction_interval", "3600"),
                         "gate interval")
    if not gate_interval:
        raise ValueError("Invalid disease introduction interval")
    fatal = Counter()
    verified_draws = 0
    counts = Counter()
    draws = defaultdict(lambda: dict(attempts=0, successes=0, expected_successes=0.0, skipped=0))
    expected_faces = Counter()
    # Match each observed case/recovery to its actual draw receipt, keyed
    # by tick, strain and identity, rather than just comparing totals.
    for start, end, folder in segments:
        if spatial:
            spatial.segment(folder, prefix, start, end)
        if episodes:
            episodes.segment(folder, prefix, start, end)
        events = folder / f"{prefix}.disease.csv"
        rolls = folder / f"{prefix}.disease-rolls.csv"
        events_due = Counter()
        rolls_due = Counter()
        gates = Counter()
        selections = Counter()
        # Missing files are not zero disease. This profile requires both ledgers.
        for row in rows(events, ("tick", "event", "strain", "pixel_id")):
            tick = uint(row["tick"], "tick")
            if not start < tick <= end or row["event"] not in event_kinds:
                raise ValueError("Invalid disease event")
            counts[row["event"]] += 1
            kind = row["event"]
            if kind == "fatal":
                fatal[(int(row["pixel_id"]), tick)] += 1
            if kind in ("introduction", "transmission", "recovery"):
                events_due[(tick, row["strain"], row["pixel_id"], kind)] += 1
        required = ("tick", "roll_kind", "drawn", "success", "winning_faces",
                    "total_faces", "skip_reason", "strain", "pixel_id")
        if strict:
            required += ("roll", "base_winning_faces", "exposure_modifier_percent")
        if treated:
            required += ("prevention_faces",)
            # Stream the paid-treatment ledger by tick, retaining only one tick.
            services = iter(rows(folder / f"{prefix}.water-treatment.csv",
                ("tick", "recipient_id", "provider_id", "community_id", "hearth",
                 "level", "wood_before", "wood_after")))
            current = next(services, None)
            service_tick = 0
            service_levels = {}
            def advance_service(target):
                nonlocal current, service_tick, service_levels
                while current is not None:
                    at = uint(current["tick"], "treatment tick")
                    if at > target:
                        break
                    if not start < at <= end or at < service_tick:
                        raise ValueError("Invalid water treatment chronology")
                    if at != service_tick:
                        service_levels = {}
                        service_tick = at
                    recipient = uint(current["recipient_id"], "recipient")
                    provider = uint(current["provider_id"], "provider")
                    level = uint(current["level"], "level", 5)
                    before = uint(current["wood_before"], "fuel before")
                    after = uint(current["wood_after"], "fuel after")
                    if (recipient < 3 or provider < 3 or not level or recipient in service_levels
                            or not uint(current["community_id"], "community") or before != after + 1
                            or uint(current["hearth"], "hearth") >= int(info["map_width"])*int(info["map_height"])):
                        raise ValueError("Invalid paid water treatment")
                    service_levels[recipient] = level
                    prevention["paid_drinks"] += 1
                    prevention["fuel_units"] += 1
                    current = next(services, None)
        if polluted:
            required += pollution_fields
        polluted_draws.clear()
        pollution_tick = 0
        for row in rows(rolls, required):
            tick, kind = uint(row["tick"], "tick"), row["roll_kind"]
            if not start < tick <= end or kind not in kinds:
                raise ValueError("Invalid disease roll")
            if polluted:
                if tick != pollution_tick:
                    pollution_tick = tick
                    polluted_draws.clear()
                if kind == "pollution_exposure":
                    actor = uint(row["pixel_id"], "polluted drink recipient")
                    tile = uint(row["water_tile"], "water tile")
                    burden = uint(row["organic_burden"], "organic burden", (1 << 64)-1)
                    before = uint(row["water_before"], "water before", 65535)
                    after = uint(row["water_after"], "water after", 65535)
                    resistance = uint(row["resistance"], "resistance", 100)
                    if (actor < 3 or actor in polluted_draws or row["strain"] != "0" or tick % 60 or
                            tile >= int(info["map_width"])*int(info["map_height"]) or not burden or
                            not before or after != before-1 or row["drawn"] != "1" or
                            uint(row["base_winning_faces"], "base risk", 10000) != 2000*(200-resistance)//200):
                        raise ValueError("Pollution exposure lacks a real local water debit")
                    if continuous and not 0 <= tick-uint(row["water_source_tick"], "source tick") < 60:
                        raise ValueError("Pollution draw outside actual exposure window")
                    polluted_draws.add(actor)
                elif kind == "annual_exposure" and annual:
                    p = proposal(seed, (tick-1)//43200+1, 43200, info["spectrum_rate_policy_version"])
                    actor = uint(row["pixel_id"], "annual exposure actor")
                    resistance = uint(row["resistance"], "annual resistance", 100)
                    if tick != annual_tick:
                        annual_draws.clear()
                        annual_tick = tick
                    if (not tick or tick % 60 or not 0 <= tick-p["tick"] < 60 or
                            p["family"] not in (4, 5) or p["conditional_face"] != 10 or
                            row["strain"] != str(p["family"]-4) or actor < 3 or actor in annual_draws or
                            (p["severity"] == 1 and annual_draws) or row["drawn"] != "1" or
                            uint(row["base_winning_faces"], "annual base risk", 10000) != 2000*(200-resistance)//200 or
                            uint(row["exposure_modifier_percent"], "annual magnitude") != 10*p["severity"] or
                            any(row[k] for k in pollution_fields if k != "resistance")):
                        raise ValueError("Annual disease exposure does not match seeded activation")
                    annual_draws.add(actor)
                elif any(row[k] for k in pollution_fields):
                    raise ValueError("Unexpected polluted drink provenance")
            record = draws[kind]
            group = (tick, row["strain"])
            if kind == "introduction_exposure":
                selections[group] += 1
            if row["drawn"] == "0":
                if (kind != "introduction_exposure" or row["skip_reason"] not in
                        ("protected_citizen", "dead", "immune", "already_ill") or
                        any(row[k] for k in ("success", "winning_faces", "total_faces")) or
                        (strict and any(row[k] for k in ("roll", "base_winning_faces",
                                                         "exposure_modifier_percent")))
                        or (treated and row["prevention_faces"])):
                    raise ValueError("Invalid skipped disease opportunity")
                record["skipped"] += 1
                continue
            faces = uint(row["winning_faces"], "winning faces", 10000)
            if (row["drawn"] != "1" or row["total_faces"] != "10000"
                    or row["success"] not in ("0", "1") or row["skip_reason"]):
                raise ValueError("Invalid actual disease draw")
            if (faces == 0 and row["success"] == "1") or (faces == 10000 and row["success"] == "0"):
                raise ValueError("Impossible disease outcome")
            if strict:
                raw = uint(row["roll"], "actual disease roll", 9999)
                base = uint(row["base_winning_faces"], "base disease chance", 10000)
                modifier = uint(row["exposure_modifier_percent"], "exposure modifier")
                reduction = 0
                if treated:
                    advance_service(tick)
                    reduction = uint(row["prevention_faces"], "prevention faces", 5*prevention_per_level)
                    expected = (prevention_per_level * service_levels.get(int(row["pixel_id"]), 0)
                                if kind in ("introduction_exposure", "pollution_exposure") and row["strain"] == "0" and service_tick == tick else 0)
                    # Continuous pollution draws match the selected drink's
                    # actual earlier treatment through independent spatial replay.
                    if not (continuous and kind == "pollution_exposure") and reduction != expected:
                        raise ValueError("Disease prevention lacks matching paid treatment")
                    prevention["exposures_modified"] += int(reduction > 0)
                modified = min(10000, base * modifier // 100)
                effective = max(0, modified-reduction)
                if treatment_version == "2":
                    effective = modified if modified in (0, 10000) else max(1, effective)
                if treated:
                    prevention["winning_faces_removed"] += modified-effective
                if faces != effective or (raw < faces) != (row["success"] == "1"):
                    raise ValueError("Disease draw disagrees with threshold or modifier")
                if kind == "introduction_gate" and (
                        base != gate_faces or modifier != 100 or tick % gate_interval
                        or row["pixel_id"] != "0"):
                    raise ValueError("Disease gate disagrees with compiled policy")
                verified_draws += 1
            record["attempts"] += 1
            record["successes"] += int(row["success"])
            expected_faces[kind] += faces
            if kind == "introduction_gate" and row["success"] == "1":
                gates[group] += 1
            outcome = {"introduction_exposure": "introduction",
                       "pollution_exposure": "introduction",
                       "annual_exposure": "introduction",
                       "contact_exposure": "transmission",
                       "recovery_immunity": "recovery"}.get(kind)
            if outcome and (kind == "recovery_immunity" or row["success"] == "1"):
                rolls_due[(tick, row["strain"], row["pixel_id"], outcome)] += 1
        if treated:
            advance_service(end)
            if current is not None:
                raise ValueError("Water treatment outside segment")
        if gates != selections or events_due != rolls_due:
            raise ValueError("Disease opportunity and event receipts do not reconcile")
    if expected_fatalities is not None and fatal != Counter(expected_fatalities):
        raise ValueError("Disease fatality identities do not match mortality ledger")
    if counts["fatal"] != disease_deaths:
        raise ValueError("Disease fatality ledger mismatch")
    for kind in kinds:
        draws[kind]["expected_successes"] = expected_faces[kind] / 10000
    return dict(events={kind: counts[kind] for kind in event_kinds},
                opportunities=dict(draws), raw_dice_faces_recorded=strict,
                verified_draws=verified_draws,
                **({"episode_replay": dict(infections=episodes.infections,
                    recoveries=episodes.recoveries, fatal_episodes=episodes.deaths,
                    active_illness=sum(v[0] == "ill" for v in episodes.active.values()),
                    active_immunity=sum(v[0] == "immune" for v in episodes.active.values()))}
                   if episodes else {}),
                **({"disease_magnitude": dict(severity_counts={str(i): episodes.severity_counts[i] for i in range(1, 11)},
                    damage_pulses=episodes.damage_pulses, health_lost=episodes.health_lost)}
                   if episode_version in ("2", "3") else {}),
                **({"annual_disease_cohort": dict(events=episodes.annual_frames,
                    candidates=episodes.annual_candidates, selected=episodes.annual_selected)}
                   if episode_version == "3" else {}),
                **({"pollution": dict(deposited=spatial.deposited, recovered=spatial.recovered,
                    contaminated_drinks=spatial.drinks, matched_draws=spatial.draws,
                    polluted_tiles=len(spatial.burden),
                    **(dict(carried_water_gathered=spatial.gathered, carried_water_consumed=spatial.consumed)
                       if spatial.version in ("2", "3", "4", "5") else {}))} if spatial else {}),
                **({"water_treatment": {k: prevention[k] for k in ("paid_drinks", "fuel_units",
                    "exposures_modified", "winning_faces_removed")}} if treated else {}))
