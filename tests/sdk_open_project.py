"""Check the score-copy worker's file and edition boundaries with both public SDK editions."""
from pathlib import Path
import sys
import unittest

root = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(root / "third_party/ostf-sdk/writer-sdk.zip"), str(root / "src/ui")]
from ostf_sdk import OstfpLimits, SdkError
from sdk_writer import open_review_source


class OpenReviewedSource(unittest.TestCase):
    def test_open_exact_bytes_in_the_reviewed_edition(self):
        limits = OstfpLimits(max_archive_bytes=64 << 20, max_members=1024, max_expanded_bytes=128 << 20)
        for name, packaged, candidate in (
            ("02-expanded-song.ostf", False, False), ("direct-clips.ostfp", True, False),
            ("portable-dsp.candidate.ostf", False, True), ("portable-dsp.candidate.ostfp", True, True),
        ):
            with self.subTest(name=name):
                data = (root / "tests/fixtures/sdk" / name).read_bytes()
                self.assertEqual(open_review_source(data, limits, packaged, candidate).original.copy_bytes(), data)
                with self.assertRaisesRegex(ValueError, "file type"):
                    open_review_source(data, limits, not packaged, candidate)
                with self.assertRaisesRegex(ValueError, "edition"):
                    open_review_source(data, limits, packaged, not candidate)
                with self.assertRaises(SdkError) as caught:
                    open_review_source(data, OstfpLimits(len(data) - 1, 1024, 128 << 20), packaged, candidate)
                self.assertEqual(caught.exception.diagnostic.code, "SDK.RESOURCE_LIMIT")


if __name__ == "__main__":
    unittest.main()
