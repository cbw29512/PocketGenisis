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

    def test_route_intermediate_stock_and_forgery(self):
        ledger = MaterialLocations("2")
        ledger.change(101, 2, 0)
        ledger.change(104, 0, 1)
        ledger.transfer((5, 3, 4, 1, 101, 102, 2, 1, 104, 0))
        ledger.transfer((6, 3, 4, 1, 102, 103, 1, 0, 104, 0))
        with self.assertRaises(ValueError):
            ledger.transfer((7, 3, 4, 1, 103, 104, 1, 0, 104, 1))
        ledger.transfer((7, 3, 4, 1, 103, 104, 1, 0, 104, 0))
        self.assertEqual(ledger.stock, {101: (1, 0), 104: (1, 1)})

if __name__ == "__main__":
    unittest.main()
