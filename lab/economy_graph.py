"""One resource -> technology -> proposed career graph; never unlocks runtime work.

The approved technology and balance catalogs remain authoritative. The graph
adds explicit named careers and input/output categories, not quantities or
operational evidence. Existing actual owners are separate from proposed roles.
"""
import json
import re
from pathlib import Path
from lab.validate_technology_catalog import validate as validate_technology
from lab.technology_qualification import audit as validate_runtime
from lab.technology_balance import validate_balance

ROOT = Path(__file__).resolve().parent.parent
KINDS = frozenset(('natural','renewable','managed_renewable','stock','capacity','condition','knowledge','access','category','service'))
ID = re.compile(r'[a-z][a-z0-9_]*\Z')
# Existing paid task owners may support multiple planned specialties; this
# is NOT distinct career admission or blanket proof of technology benefits.
EXISTING_SUPPORT = {'shelter': (2,), 'food_storage': (7,), 'farming': (4,),
    'irrigation': (5,), 'husbandry': (6,), 'soil_amendment': (5,), 'drying': (8,),
    'wound_care': (9,), 'hide_processing': (10,), 'cordage': (10,),
    'sewing': (10,), 'clothing': (10,), 'protective_armor': (10,),
    'military_equipment': (10,), 'ore_recognition': (11,), 'oral_teaching': (13,), 'water_sources': (14,), 'waste_separation': (15,), 'food_identification': (16,), 'animal_tracking': (17,), 'cooperative_hunting': (18,), 'seasonal_observation': (19,), 'migration_routes': (20,), 'carrying': (21,)}


def records(path, count):
    out = []
    for i, line in enumerate(path.read_text().splitlines(), 1):
        if not line.strip() or line.startswith('#'):
            continue
        parts = line.split('|')
        if len(parts) != count or any(not p or p != p.strip() for p in parts):
            raise ValueError(f'{path.name}:{i}: invalid row')
        out.append(parts)
    return out


def graph(catalog, balance, runtime, resources, links, source, role_source):
    validate_technology(catalog)
    validate_balance(catalog, balance)
    rt = validate_runtime(catalog, runtime, source)
    nodes = {r['id']: r for r in catalog['nodes']}
    effects = {r['id']: r for r in balance['technologies']}
    res = {}
    for ident, kind, owner in resources:
        if not ID.fullmatch(ident) or ident in res or kind not in KINDS or not owner:
            raise ValueError(f'Invalid or duplicate resource: {ident}')
        res[ident] = (kind, owner)
    if set(catalog['material_need_contract']['kinds']) - res.keys():
        raise ValueError('Catalog material category has no resource definition')
    if 'labor_time' not in res or res['labor_time'][0] != 'capacity':
        raise ValueError('Single finite labor owner missing')
    # Natural endowments are creation-time inputs. Technology cannot invent
    # land, ore or sunlight; even a knowledge unlock is only availability.
    seen, names, producers, consumers = set(), set(), {}, {}
    result = []
    actual = {x['catalog_id']: x['id'] for x in runtime['runtime']}
    registered = set(int(v) for v in re.findall(r'\b\w+\s*=\s*(\d+)', role_source.split('enum class Role',1)[1].split('};',1)[0]))
    for ident, name, inputs, outputs in links:
        if ident not in nodes or ident in seen or len(name) < 3 or name.casefold() in names:
            raise ValueError(f'Invalid or duplicate technology career: {ident}')
        seen.add(ident);names.add(name.casefold())
        ins = ['labor_time', *inputs.split(',')]; outs = outputs.split(',')
        if len(set(ins)) != len(ins) or len(set(outs)) != len(outs) or (set(ins)|set(outs))-res.keys():
            raise ValueError(f'Duplicate or undefined resource link: {ident}')
        if any(res[k][0] in ('natural','access','category') for k in outs):
            raise ValueError(f'Technology cannot produce a natural endowment or access flag: {ident}')
        for k in outs: producers.setdefault(k, []).append(ident)
        for k in ins: consumers.setdefault(k, []).append(ident)
        # Reuse authoritative per-stage alternative groups, not flattening
        # alternatives into a requirement to debit every member.
        needs = nodes[ident].get('material_needs', {})
        for groups in needs.values():
            for group in groups:
                if set(group)-res.keys():
                    raise ValueError(f'Unregistered material category: {ident}')
                for k in group: consumers.setdefault(k, []).append(ident)
        support = EXISTING_SUPPORT.get(ident, ())
        if support and (ident not in actual or not set(support)<=registered):
            raise ValueError(f'Unknown supporting runtime role: {ident}')
        result.append(dict(technology=ident, career_id='career_'+ident, career=name,
            tech_levels=100 if ident=='artificial_intelligence' else 5, career_levels=5,
            career_benefit_bp_per_level=100, career_penalty_bp_per_level=50,
            benefit=effects[ident]['benefit'], penalty=effects[ident]['penalty'],
            prerequisites=nodes[ident]['requires'], operating_inputs=ins, outputs=outs,
            material_need_groups=needs, runtime_research_id=actual.get(ident),
            existing_supporting_roles=list(support), status='planned_not_qualified'))
    if seen != nodes.keys():
        raise ValueError('Every technology must have exactly one proposed career')
    if sum(r['tech_levels'] for r in result) != 5*(len(nodes)-1)+100:
        raise ValueError('AI endgame progression missing')
    # Missing producers for derived stock are explicit wiring candidates,
    # not manufactured amounts granted at creation. Some already have a
    # separate current resource owner and still need producer reconciliation.
    gaps = sorted(k for k in consumers if res[k][0]=='stock' and k not in producers)
    return dict(resource_categories=len(res), technology_designs=len(result),
        proposed_careers=len(result), technology_levels=sum(r['tech_levels'] for r in result),
        actual_research_ids=rt['runtime_rules'], actual_registered_paid_roles=len(registered),
        fully_qualified_runtime_links=0, stock_inputs_without_graph_producer=gaps,
        resource_definitions={k:dict(kind=v[0], owner=v[1], creation_endowment=v[0] in ('natural','renewable'))
                              for k,v in sorted(res.items())},
        links=result)


def load(root=ROOT):
    lab=root/'lab'
    catalog,balance,runtime=(json.loads((lab/f'{name}.json').read_text()) for name in
        ('technology_catalog','technology_balance_contract','technology_runtime_contract'))
    return graph(catalog,balance,runtime,records(lab/'resource_catalog.tsv',3),
        records(lab/'economy_links.tsv',4),(root/'core/discovery.hpp').read_text(),
        (root/'core/career_role_registry.hpp').read_text())


if __name__=='__main__':
    result=load()
    print(json.dumps({k:v for k,v in result.items() if k not in ('links','resource_definitions')},indent=2))
