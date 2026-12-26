"""Check each clock in the duration dialog against literal provider Offer bytes."""
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
fixtures = root / "tests/fixtures/sdk"
examples = root / "examples/score-interchange"
sys.path.insert(0, str(root / "third_party/ostf-sdk/writer-sdk.zip"))
from ostf_sdk import OstfpLimits, package_score

host = sys.argv[1]
score = examples / "two-tempos.ostf"
audio = fixtures / "portable-dsp.candidate.ostfp"
frame_cases = json.loads((fixtures / "source-frame-limits.json").read_bytes())
count = 0

with TemporaryDirectory() as tmp:
    folder = Path(tmp)
    offer = folder / "offer.json"

    def check(doc, selector, start, end, literal, expected, error=False):
        global count
        before = doc.read_bytes()
        raw = ('{"maxDurationSeconds":' + literal + '}').encode()
        offer.write_bytes(raw)
        process = subprocess.run([host, "--sdk-duration", doc, sys.executable, offer, str(start), str(end), *selector],
                                 capture_output=True, text=True, timeout=130)
        assert before == doc.read_bytes() and raw == offer.read_bytes()
        if error:
            assert process.returncode != 0 and expected in process.stderr, (selector, process.stderr)
        else:
            assert process.returncode == 0 and process.stdout.strip() == expected, (selector, process.stderr, process.stdout)
        count += 1

    check(score, ["source"], 480, 1440, "0.72", "within-limit")
    check(score, ["source"], 480, 1441, "0.72", "incompatible")
    check(score, ["source"], 480, 1440, "0.719999999999999999", "incompatible")
    check(score, ["source"], 480, 480, "1", "SDK.INVALID_ARGUMENT", True)
    check(score, ["source"], 480, 1921, "1", "SDK.UNRESOLVED_RESOURCE", True)
    check(score, ["source"], 0, 480, '"0.72"', "SDK.INVALID_STRUCTURE", True)
    visit = ["visit", "reversed", "ba"]
    check(score, visit, 0, 480, "0.24", "within-limit")
    check(score, visit, 0, 480, "0.239999999999999999", "incompatible")
    check(score, visit, 0, 1921, "2", "SDK.UNRESOLVED_RESOURCE", True)
    fixed = folder / "baseline.ostf"
    data = json.loads(score.read_bytes())
    data["version"] = "5.4.0"
    fixed.write_text(json.dumps(data), encoding="utf-8")
    check(fixed, visit, 0, 480, "0.24", "within-limit")
    check(fixed, ["source"], 0, 480, "1", "No matching duration target", True)

    data["performancePlans"][0]["visits"].append({**data["performancePlans"][0]["visits"][0],
                                                 "id": "repeat", "ordinal": 1})
    fixed.write_text(json.dumps(data), encoding="utf-8")
    check(fixed, ["visit", "reversed", "repeat"], 1920, 2400, "0.24", "within-limit")
    check(fixed, ["visit", "reversed", "repeat"], 0, 480, "0.24", "SDK.UNRESOLVED_RESOURCE", True)

    packaged = folder / "two-tempos.ostfp"
    limits = OstfpLimits(64 << 20, 1024, 128 << 20)
    packaged.write_bytes(package_score(score.read_bytes(), limits, "duration", "Two tempos").original.copy_bytes())
    check(packaged, ["source"], 480, 1440, "0.72", "within-limit")
    check(packaged, visit, 0, 480, "0.24", "within-limit")

    for case in frame_cases["cases"]:
        asset = case.get("assetId", frame_cases["assetId"])
        expected = case.get("error") or case["result"]
        if asset != frame_cases["assetId"]:
            expected = "No matching duration target"  # The menu lists Production IDs.
        start = case["startFrame"]
        check(audio, ["frames", asset], start, start + case["frameCount"], case["limit"], expected, "error" in case)
print(f"Verified {count} duration comparisons through the native Studio reader.")
