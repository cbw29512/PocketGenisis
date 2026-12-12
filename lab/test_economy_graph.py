"""Design graph validation: never count a catalog entry as runtime wiring."""
import copy
import json
import unittest
from pathlib import Path
from lab.economy_graph import graph, load, records

ROOT=Path(__file__).resolve().parent.parent

class EconomyGraphTest(unittest.TestCase):
    def setUp(self):
        lab=ROOT/'lab'
        self.catalog,self.balance,self.runtime=(json.loads((lab/f'{name}.json').read_text()) for name in
            ('technology_catalog','technology_balance_contract','technology_runtime_contract'))
        self.resources=records(lab/'resource_catalog.tsv',3)
        self.links=records(lab/'economy_links.tsv',4)
        self.source=(ROOT/'core/discovery.hpp').read_text()
        self.roles=(ROOT/'core/career_role_registry.hpp').read_text()

    def validate(self, resources=None, links=None):
        return graph(self.catalog,self.balance,self.runtime,
            self.resources if resources is None else resources,
            self.links if links is None else links,self.source,self.roles)

    def test_entire_catalog_unique_careers_and_levels(self):
        result=load()
        self.assertEqual(result['technology_designs'],len(self.catalog['nodes']))
        self.assertEqual(result['proposed_careers'],len(self.catalog['nodes']))
        self.assertEqual(result['technology_levels'],5*(len(self.catalog['nodes'])-1)+100)
        self.assertEqual(result['actual_research_ids'],len(self.runtime['runtime']))
        self.assertEqual(result['fully_qualified_runtime_links'],0)
        self.assertTrue(all(r['career_levels']==5 and r['status']=='planned_not_qualified'
                            and 'labor_time' in r['operating_inputs'] for r in result['links']))
        self.assertFalse(result['resource_definitions']['steel']['creation_endowment'])
        self.assertFalse(result['resource_definitions']['livestock_population']['creation_endowment'])
        self.assertTrue(result['resource_definitions']['iron_ore']['creation_endowment'])
        self.assertIn('glass',result['stock_inputs_without_graph_producer'])

    def test_unknown_resource_duplicate_career_and_missing_link_rejected(self):
        for change in ('resource','career','missing','natural'):
            links=copy.deepcopy(self.links)
            if change=='resource':links[0][2]='invented_stock'
            if change=='career':links[1][1]=links[0][1]
            if change=='missing':links.pop()
            if change=='natural':links[0][3]='iron_ore'
            with self.subTest(change=change), self.assertRaises(ValueError):
                self.validate(links=links)

    def test_existing_material_groups_cannot_disappear(self):
        resources=[r for r in self.resources if r[0]!='accessible_finite_deposit']
        with self.assertRaisesRegex(ValueError,'material category'):
            self.validate(resources=resources)
