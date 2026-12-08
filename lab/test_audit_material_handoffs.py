import unittest
from audit_material_handoffs import MaterialLocations

class MaterialHandoffsTest(unittest.TestCase):
    def test_conserved_transfer(self):
        ledger = MaterialLocations()
        ledger.change(101, 2, 0)
        ledger.change(102, 0, 1)
        ledger.transfer((5, 3, 4, 1, 101, 102, 2, 1))
        self.assertEqual(ledger.stock, {101: (1, 0), 102: (1, 1)})
        with self.assertRaises(ValueError):
            ledger.transfer((6, 3, 4, 1, 101, 102, 1, 0))
        ledger.change(102, -1, -1)
        self.assertEqual(ledger.stock, {101: (1, 0)})

if __name__ == "__main__":
    unittest.main()
