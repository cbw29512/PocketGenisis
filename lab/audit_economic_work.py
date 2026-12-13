"""Reconcile completed economic work with independent engine counters.

No task count is interpreted as a year of employment or a skill rank.
Stream receipts by segment; memory does not grow with lifetime population.
"""
import argparse
import json
import logging
from collections import Counter
from pathlib import Path

from observatory_evidence import rows, uint, pixel_id
from observatory_segment_prefix import committed_prefix
from audit_food_council import initial as council_initial, boundary as council_boundary
from audit_polity_membership import segment as polity_segment
from audit_residence_prefix import ResidenceAudit
from audit_food_barter import FIELDS as BARTER_FIELDS, TOTALS as BARTER_TOTALS, initial as barter_initial, exchange as barter_exchange, boundary as barter_boundary
from audit_material_work import FIELDS as MATERIAL_FIELDS, boundary as material_boundary, capacities
from audit_manure_work import receipts as manure_receipts, death_drops, cargo_slots
from audit_cordage_work import FIELDS as CORDAGE_FIELDS, boundary as cordage_boundary
from audit_food_sites import FoodSites, SITE_FIELDS
from audit_food_stocks import FoodStockAudit
from audit_construction_tools import ConstructionToolAudit
from audit_material_handoffs import MaterialLocations
from audit_material_tools import MaterialTools
from audit_material_market import MaterialMarket
from audit_enclosure_stocks import EnclosureStocks

LOG = logging.getLogger(__name__)
METRICS = ("crop_harvests", "crop_units", "livestock_meat",
           "food_deposited", "meals", "cooking_wood")
MANURE_FIELDS = ("manure_feed", "manure_produced", "manure_stored",
                 "manure_carried", "manure_applied", "manure_lost")
MANURE_COUNTERS = ("manure_feed", "manure_produced", "manure_applied", "manure_lost")
STOCKS = {
    "farm-work": ("food", "water", "stage"),
    "livestock-work": ("herd", "wild", "meat", "source_food", "source_water",
                       "pen_food", "pen_water", "fodder"),
    "food-work": ("food", "balance", "pending", "fuel", "hunger"),
}
ROLES = {
    "farm-work": {"plant": 4, "tend": 4, "harvest": 4, "distribute": 5, "supply_seed": 5},
    "livestock-work": dict.fromkeys(("capture", "harvest", "supply_food", "supply_water",
                                     "store_fodder"), 6),
    "food-work": {"deposit": 7, "start_drying": 8, "cook": 0},
}


def transaction(table, row, cooking_effect=False):
    task = row["task"]
    actor = int(pixel_id(row["actor_id"]))
    role = uint(row["role_id"], "role")
    level = uint(row["retained_level"], "retained level", 5)
    community = int(pixel_id(row["community_id"]))
    if (task not in ROLES[table] or not actor or (level and not community) or
            role != (ROLES[table][task] if actor >= 3 else 0)):
        raise ValueError("Invalid work attribution")
    a = {k: uint(row[k+"_before"], k) for k in STOCKS[table]}
    b = {k: uint(row[k+"_after"], k) for k in STOCKS[table]}
    d = {k: b[k]-a[k] for k in a}
    totals = Counter()
    valid = False

    def only_changes(*allowed):
        # A valid debit/credit must not conceal unrelated stock changes.
        return all(delta == 0 for key, delta in d.items() if key not in allowed)
    if table == "farm-work":
        known = uint(row["actor_knows"], "actor knows", 1)
        learned = uint(row["lesson_mask"], "lesson mask", 7)
        if not known and learned != 7:
            raise ValueError("Unqualified farm work")
        traded = barter_exchange(row, d["food"], d["water"], d["stage"])
        if task == "plant":
            valid = a["stage"] == 0 and d == {"stage": 1, "food": -2, "water": -1}
        elif task == "tend":
            valid = 1 <= a["stage"] <= 3 and d == {"stage": 1, "food": 0, "water": -1}
        elif task == "harvest":
            valid = a["stage"] == 4 and b["stage"] == 0 and 2 <= d["food"] <= 8 and not d["water"]
            totals.update(crop_harvests=1, crop_units=d["food"])
        else:
            valid = not d["stage"] and d["water"] == traded and (
                d["food"] > 0 if task == "supply_seed" else d["food"] < 0)
    elif table == "livestock-work":
        if task == "capture":
            valid = (d["herd"] == 1 and d["wild"] == -1 and
                     only_changes("herd", "wild"))
        elif task == "harvest":
            valid = (d["herd"] == -1 and d["meat"] > 0 and
                     only_changes("herd", "meat"))
            totals["livestock_meat"] = d["meat"]
        elif task == "store_fodder":
            # Existing livestock::choose requires a distinct adjacent source tile.
            valid = (d["fodder"] > 0 and d["fodder"] == -d["source_food"] and
                     only_changes("fodder", "source_food"))
        else:
            stock = task.removeprefix("supply_")
            valid = (d["pen_"+stock] > 0 and d["pen_"+stock] == -d["source_"+stock] and
                     only_changes("pen_"+stock, "source_"+stock))
    else:
        recipient = int(pixel_id(row["recipient_id"]))
        if task == "cook":
            valid = (bool(recipient) and d["fuel"] == -1 and -(7 if cooking_effect else 6) <= d["hunger"] <= -1 and
                     only_changes("fuel", "hunger"))
            totals.update(meals=1, cooking_wood=1)
        elif task == "deposit":
            valid = (not recipient and d["food"] == -1 and d["balance"] == 1 and
                     only_changes("food", "balance"))
            totals["food_deposited"] = 1
        else:
            valid = (not recipient and d["food"] == -1 and d["fuel"] == -1 and
                     a["pending"] == 0 and b["pending"] == 1 and
                     only_changes("food", "fuel", "pending"))
            totals["food_deposited"] = 1
    if not valid:
        raise ValueError(f"Invalid resource transaction: {table}/{task}")
    return actor, role, totals


def manure_boundary(folder, prefix, start, end, previous, version, slots=64, pens=1):
    """Stream conserved physical stocks; no inferred health exposure."""
    fields = MANURE_FIELDS + (("pollution_recovered", "pollution_burden", "polluted_tiles")
                              if version in ("2", "3", "4", "5", "6") else ())
    first = last = None
    last_tick = None
    for row in rows(folder / f"{prefix}.services.csv", ("tick", *fields)):
        tick = uint(row["tick"], "manure tick")
        observed = {key: uint(row[key], key, (1 << 64)-1) for key in fields}
        recovered = observed.get("pollution_recovered", 0)
        if version in ("2", "3", "4", "5", "6") and (recovered > observed["manure_lost"] or
                observed["pollution_burden"] != observed["manure_lost"] - recovered or
                observed["polluted_tiles"] > min(6000, observed["pollution_burden"]) or
                bool(observed["polluted_tiles"]) != bool(observed["pollution_burden"])):
            raise ValueError("Invalid organic pollution inventory")
        if (not start <= tick <= end or (last_tick is not None and tick <= last_tick) or
                (version != "6" and observed["manure_produced"] != observed["manure_feed"] // 2) or
                observed["manure_stored"] > 64*pens or observed["manure_carried"] > (4*slots if version in ("3", "4", "5", "6") else 12) or
                observed["manure_produced"] + recovered != sum(observed[k] for k in MANURE_FIELDS[2:])):
            raise ValueError("Invalid conserved manure inventory")
        if first is None:
            if tick != start or observed != previous:
                raise ValueError("Missing or inconsistent manure segment origin")
            first = observed
        elif (any(observed[k] < last[k] for k in MANURE_COUNTERS) or
              recovered < last.get("pollution_recovered", 0)):
            raise ValueError("Manure cumulative counter regressed")
        last, last_tick = observed, tick
    if last_tick != end:
        raise ValueError("Missing manure segment boundary")
    return last


def audit(root, through):
    info, segments = committed_prefix(root, through)
    prefix = f"seed-{info['requested_seed']}"
    previous = dict.fromkeys(METRICS, 0)
    manure_version = info.get("manure_cargo_lifecycle_version")
    if manure_version not in (None, "1", "2", "3", "4", "5", "6"):
        raise ValueError("Unsupported manure cargo lifecycle policy")
    slots = cargo_slots(info)
    pen_version = info.get("enclosure_stock_version")
    if pen_version not in (None, "1") or bool(pen_version) != (manure_version == "6"):
        raise ValueError("Unsupported enclosure stock policy")
    pens = uint(info["enclosure_count"], "enclosure count", 8) if pen_version else 1
    enclosures = EnclosureStocks(pens) if pen_version else None
    manure_previous = dict.fromkeys(MANURE_FIELDS, 0)
    if manure_version in ("2", "3", "4", "5", "6"):
        manure_previous.update(pollution_recovered=0, pollution_burden=0, polluted_tiles=0)
    council_version = info.get("food_council_version")
    if council_version not in (None, "1", "2", "3"):
        raise ValueError("Unsupported food council policy")
    mandate_version = info.get("military_mandate_version")
    if mandate_version not in (None, "1") or (mandate_version and council_version != "3"):
        raise ValueError("Unsupported military mandate policy")
    council_previous = council_initial(council_version, bool(mandate_version))
    polity_version = info.get("polity_membership_version")
    if polity_version not in (None, "1", "2") or (polity_version and council_version != "3"):
        raise ValueError("Unsupported polity membership policy")
    residence_version = info.get("residence_evidence_version")
    if residence_version not in (None, "1"):
        raise ValueError("Unsupported residence evidence policy")
    residence = ResidenceAudit() if residence_version else None
    polity_members = 0
    polity_previous = {}
    polity_transitions = 0
    barter_version = info.get("food_barter_version")
    if barter_version not in (None, "1", "2", "3", "4") or (barter_version in ("2", "3", "4") and council_version != "3"):
        raise ValueError("Unsupported food barter policy")
    barter_previous = barter_initial(barter_version)
    batch = info.get("material_batch_version")
    if batch not in (None, "1") or (batch and info.get("work_accident_version") not in ("3", "4")):
        raise ValueError("Unsupported material batch policy")
    multiple = batch == "1"
    material_version = info.get("material_work_version")
    if material_version not in (None, "1", "2", "3"):
        raise ValueError("Unsupported material work policy")
    raw_slots, location_slots = capacities(info)
    handoff_version = info.get("material_handoff_version")
    if handoff_version not in (None, "1", "2") or (handoff_version and info.get("clothing_work_version") not in ("2", "3", "4")):
        raise ValueError("Unsupported material handoff evidence")
    demand = info.get("material_demand_version")
    if demand not in (None,"1") or (demand and handoff_version!="2"):
        raise ValueError("Unsupported material demand policy")
    locations = MaterialLocations(handoff_version, demand=="1") if handoff_version else None
    baskets=info.get("carrying_version")=="1"
    basket_total=0
    material_previous = dict.fromkeys(MATERIAL_FIELDS, 0)
    manure_paid = info.get("manure_paid_work_version")
    if (manure_paid not in (None, "1", "2", "3") or
            (manure_paid == "1" and manure_version != "2") or
            (manure_paid in ("2", "3") and (manure_version not in ("3", "4", "5", "6") or info.get("work_accident_version") not in ("3", "4")))):
        raise ValueError("Unsupported manure work policy")
    cordage_version = info.get("cordage_work_version")
    if cordage_version not in (None, "1", "2") or (cordage_version and not material_version):
        raise ValueError("Unsupported cordage work policy")
    cordage_previous = dict.fromkeys(CORDAGE_FIELDS, 0)
    clothing = info.get("clothing_work_version")
    if clothing not in (None, "1", "2", "3", "4") or bool(clothing) != (cordage_version == "2"):
        raise ValueError("Unsupported clothing policy")
    implements = MaterialTools(clothing) if clothing in ("3", "4") else None
    material_market = MaterialMarket() if clothing == "4" else None
    equipment = info.get("equipment_production_evidence_version")
    if equipment not in (None, "1", "2") or (equipment and clothing != "4"):
        raise ValueError("Unsupported equipment production policy")
    if equipment:
        material_previous["equipment_made"] = 0
    if clothing:
        material_previous["garments_made"] = 0
        cordage_previous["consumed_total"] = 0
    preservation = info.get("unified_preservation_version")
    if preservation not in (None, "1", "2", "3"):
        raise ValueError("Unsupported food preservation policy")
    preservation_bp = {"1": 10, "2": 100, "3": 100}.get(preservation, 0)
    cooking_effect = info.get("cooking_effect_version")
    if cooking_effect not in (None, "1") or (cooking_effect and preservation != "3"):
        raise ValueError("Unsupported cooking benefit policy")
    cooking_credit = cooking_extra = 0
    site_version = info.get("food_site_evidence_version")
    if site_version not in (None, "1"):
        raise ValueError("Unsupported food site evidence policy")
    food_sites = FoodSites() if site_version else None
    stock_version = info.get("food_stock_evidence_version")
    if stock_version not in (None, "1", "2") or (stock_version and not food_sites) or (
            not stock_version and "food_store_count" in info):
        raise ValueError("Unsupported food stock evidence policy")
    ration_version = info.get("community_ration_evidence_version")
    if ration_version not in (None, "1") or (ration_version and stock_version != "2"):
        raise ValueError("Unsupported community ration evidence policy")
    food_stocks = FoodStockAudit(uint(info["food_store_count"], "food store count", 8),
                                stock_version == "2", ration_version == "1") if stock_version else None
    tool_version = info.get("construction_tool_audit_version")
    if tool_version not in (None, "1"):
        raise ValueError("Unsupported construction tool evidence policy")
    tools = ConstructionToolAudit() if tool_version else None
    activity, role_counts = Counter(), Counter()
    for start, end, folder in segments:
        if residence:
            residence.segment(folder, prefix, start, end)
        if material_market:
            material_market.segment(folder, prefix, start, end)
        if implements:
            old_crafted, old_repairs = implements.crafted, implements.repairs
            implements.segment(folder, prefix, start, end, equipment, info.get("cooperative_hunting_version")=="1")
            crafts = implements.crafted-old_crafted
            repairs = implements.repairs-old_repairs
            activity["material-work/tool-craft"] += crafts
            activity["material-work/tool-repair"] += repairs
            role_counts["10"] += crafts+repairs
        if enclosures:
            enclosures.segment(folder, prefix, start, end)
        if locations:
            locations.segment(folder, prefix, start, end, equipment, baskets)
        if tools:
            tools.segment(folder, prefix, start, end)
        if food_sites:
            food_sites.segment(folder, prefix, start, end)
        totals = Counter()
        for table, stock in STOCKS.items():
            required = ("tick", "actor_id", "role_id", "task", "retained_level", "community_id")
            required += tuple(f"{key}_{side}" for key in stock for side in ("before", "after"))
            required += ("actor_knows", "lesson_mask") if table == "farm-work" else ()
            if barter_version and table == "farm-work":
                required += BARTER_FIELDS
            required += ("recipient_id",) if table == "food-work" else ()
            if food_sites and table == "food-work":
                required += SITE_FIELDS
            if cooking_effect and table == "food-work":
                required += ("cooking_credit_before", "cooking_credit_after")
            if preservation and table == "food-work":
                required += ("fresh_expiry",)
                if preservation == "3":
                    required += ("dried_expiry",)
            for row in rows(folder / f"{prefix}.{table}.csv", required):
                if not start <= uint(row["tick"], "tick") <= end:
                    raise ValueError("Work receipt outside segment")
                _, role, delta = transaction(table, row, cooking_effect=bool(cooking_effect))
                if cooking_effect and table == "food-work":
                    a = uint(row["cooking_credit_before"], "cooking credit", 9999)
                    b = uint(row["cooking_credit_after"], "cooking credit", 9999)
                    if row["task"] == "cook":
                        hunger = uint(row["hunger_before"], "hunger", 255)
                        level = uint(row["retained_level"], "level", 5)
                        earned = 600*level if hunger > 6 else 0
                        extra, expected = divmod(cooking_credit + earned, 10000)
                        relief = min(hunger, 6+extra)
                        if a != cooking_credit or b != expected or hunger-int(row["hunger_after"]) != relief:
                            raise ValueError("Actual cooking fractional benefit disagrees with paid level or carry")
                        cooking_credit = b
                        cooking_extra += extra
                    elif a or b:
                        raise ValueError("Non-cooking transaction invented fractional benefit")
                if preservation and table == "food-work":
                    deadline = uint(row["fresh_expiry"], "fresh expiry", (1 << 64)-1)
                    level = uint(row["retained_level"], "retained level", 5)
                    expected = (int(row["tick"]) + 240 + 240*level*preservation_bp//10000
                                if row["task"] == "deposit" else 0)
                    if deadline != expected:
                        raise ValueError("Actual fresh deadline disagrees with retained level")
                    if preservation == "3":
                        dried = uint(row["dried_expiry"], "dried expiry", (1 << 64)-1)
                        expected_dried = (int(row["tick"]) + 60 + 3600 + 36*level
                                          if row["task"] == "start_drying" else 0)
                        if dried != expected_dried:
                            raise ValueError("Actual dried deadline disagrees with retained level")
                if food_sites and table == "food-work":
                    food_sites.verify(row)
                totals.update(delta)
                activity[f"{table}/{row['task']}"] += 1
                if role:
                    role_counts[str(role)] += 1
        # Stream the committed segment. Never retain a list of all years.
        first = last = None
        prior_tick = None
        prior_metrics = None
        for row in rows(folder / f"{prefix}.years.csv", ("tick", *METRICS)):
            tick = uint(row["tick"], "year snapshot tick")
            current = {k: uint(row[k], k) for k in METRICS}
            if not start <= tick <= end or (prior_tick is not None and tick <= prior_tick):
                raise ValueError("Invalid economic snapshot chronology")
            if prior_metrics is not None and any(current[k] < prior_metrics[k] for k in METRICS):
                raise ValueError("Economic lifetime counter regressed")
            if first is None:
                first = (tick, current)
            last = (tick, current)
            prior_tick, prior_metrics = tick, current
        if first is None or first[0] != start or last[0] != end:
            raise ValueError("Missing work accounting boundary")
        initial, final = first[1], last[1]
        if initial != previous or any(final[k]-initial[k] != totals[k] for k in METRICS):
            raise ValueError(f"Economic receipts do not reconcile at tick {end}: "
                             f"expected {totals}, observed {dict((k, final[k]-initial[k]) for k in METRICS)}")
        previous = final
        if food_stocks:
            food_stocks.boundary(folder, prefix, start, end, food_sites)
        if manure_version:
            old = manure_previous
            manure_previous = manure_boundary(folder, prefix, start, end, old, manure_version, slots, pens)
            if manure_version in ("4", "5", "6"):
                dropped = 0
                for tick, _, _, units in death_drops(folder, prefix, slots):
                    if not start < tick <= end:
                        raise ValueError("Death drop outside committed segment")
                    dropped += units
                if dropped > manure_previous["manure_lost"]-old["manure_lost"]:
                    raise ValueError("Death drops exceed actual lifetime losses")
            if manure_paid:
                applied = recovered = 0
                for tick, _, role, task, a, rec in manure_receipts(folder, prefix, manure_paid, slots=slots):
                    if not start < tick <= end:
                        raise ValueError("Manure work outside committed segment")
                    activity[f"manure-work/{task}"] += 1
                    role_counts[str(role)] += 1
                    applied += a
                    recovered += rec
                if (applied != manure_previous["manure_applied"]-old["manure_applied"] or
                        recovered != manure_previous["pollution_recovered"]-old["pollution_recovered"]):
                    raise ValueError("Manure work does not reconcile to inventory")
        if council_version:
            council_previous = council_boundary(folder, prefix, start, end, council_previous,
                                               council_version, bool(mandate_version))
        if polity_version == "2":
            polity_members, polity_previous, changed = polity_segment(
                folder, prefix, start, end, polity_previous)
            polity_transitions += changed
        elif polity_version:
            polity_members = polity_segment(folder, prefix, start, end)
        if barter_version:
            barter_previous = barter_boundary(folder, prefix, start, end, barter_previous, barter_version)
        old_equipment = material_previous.get("equipment_made", 0)
        if material_version:
            material_previous = material_boundary(folder, prefix, start, end, material_previous, clothing, multiple,
                                                  raw_slots, location_slots, equipment or "1")
        if cordage_version:
            old_consumed = cordage_previous.get("consumed_total", 0)
            old = cordage_previous["produced_total"]
            cordage_previous = cordage_boundary(folder, prefix, start, end, cordage_previous, clothing, multiple,
                                                 location_slots, equipment, baskets)
            n = cordage_previous["produced_total"]-old
            activity["material-work/cordage"] += n
            role_counts["10"] += n
            if clothing:
                equipment_total = material_previous.get("equipment_made", 0)
                from audit_carrying import assemblies
                new_baskets=sum(1 for _ in assemblies(folder,prefix)) if baskets else 0
                basket_total+=new_baskets
                if cordage_previous["consumed_total"] != material_previous["garments_made"] + equipment_total+basket_total:
                    raise ValueError("Assembly input inventories disagree")
                manufactured = equipment_total-old_equipment
                made = cordage_previous["consumed_total"]-old_consumed-manufactured-new_baskets
                if made < 0 or manufactured < 0:
                    raise ValueError("Assembly output regressed")
                activity["material-work/clothing"] += made
                role_counts["10"] += made
                if equipment:
                    activity["material-work/equipment"] += manufactured
                    role_counts["10"] += manufactured
    return dict(checkpoint_tick=through, source_revision=info["source_revision"],
                scope="completed_tasks_not_employment_or_experience_years",
                tasks=dict(activity), registered_role_tasks=dict(role_counts),
                reconciled_engine_totals=previous,
                **({"paid_cooking_effect": {"extra_relief": cooking_extra,
                                           "fractional_credit": cooking_credit}} if cooking_effect else {}),
                **({"material_handoffs": locations.transfers} if locations else {}),
                **({"construction_tools": dict(tools.totals)} if tools else {}),
                **({"food_council": council_previous} if council_version else {}),
                **({"residence_history": residence.report()} if residence else {}),
                **({"polity_members": polity_members} if polity_version else {}),
                **({"polity_membership_changes": polity_transitions} if polity_version == "2" else {}),
                **({"food_barter": barter_previous} if barter_version else {}),
                **({"material_inventory": material_previous} if material_version else {}),
                **({"cordage_inventory": cordage_previous} if cordage_version else {}),
                **({"manure_inventory": manure_previous,
                    "manure_scope": ("local_organic_burden_and_recovery_not_health_exposure"
                                     if manure_version in ("2", "3", "4", "5", "6") else "physical_stock_and_loss_not_pollution_exposure")}
                   if manure_version else {}))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--through-tick", type=int, required=True)
    args = parser.parse_args()
    try:
        print(json.dumps(audit(args.root, args.through_tick), sort_keys=True))
        return 0
    except (OSError, KeyError, TypeError, ValueError):
        LOG.exception("Economic work audit failed")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
