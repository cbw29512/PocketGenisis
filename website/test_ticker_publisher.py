import tempfile
import unittest
from pathlib import Path
from website.ticker_publisher import latest_row


class TickerPublisherTests(unittest.TestCase):
    def test_partial_record_is_not_published(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "seed.csv"
            path.write_bytes(b"tick,living\n1,2\n2,")
            self.assertEqual(latest_row(path), {"tick": "1", "living": "2"})
            path.write_bytes(b"tick,living\n")
            self.assertIsNone(latest_row(path))

    def test_bounded_tail(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "seed.csv"
            path.write_bytes(b"tick,living\n" + b"123456,123456\n" * 6000 + b"123457,123458\n")
            self.assertEqual(latest_row(path), {"tick": "123457", "living": "123458"})


if __name__ == "__main__":
    unittest.main()
