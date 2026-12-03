"""Fast regression coverage for the qualification selector."""
import unittest

from scripts.ci_qualification import classify
# Keep the runtime/catalog reconciliation gate in the required host check.
from lab.test_technology_qualification import TechnologyQualificationTest, TechnologyBalanceTest


class QualificationTest(unittest.TestCase):
    def test_draft_and_dispatch(self):
        self.assertEqual(classify("pull_request", "true", [b"core/world.hpp"]), "draft")
        self.assertEqual(classify("workflow_dispatch", "", []), "full")

    def test_docs_only(self):
        self.assertEqual(classify("pull_request", "false", [b"docs/a.md", b"README.md"]), "docs-only")

    def test_fail_closed_for_source_or_unknown_paths(self):
        for path in (b"core/world.hpp", b"storage/a.hpp", b"benchmarks/elecrow/platformio.ini",
                     b".github/workflows/elecrow-observer.yml", b"scripts/ci_qualification.py",
                     b"docs/code.cpp", b"third_party/new.h", b"unknown", b"tests/test.cpp"):
            with self.subTest(path=path):
                self.assertEqual(classify("pull_request", "false", [b"docs/a.md", path]), "full")
        self.assertEqual(classify("pull_request", "false", []), "full")
        with self.assertRaises(ValueError):
            classify("pull_request", "", [b"docs/a.md"])


if __name__ == "__main__":
    unittest.main()
