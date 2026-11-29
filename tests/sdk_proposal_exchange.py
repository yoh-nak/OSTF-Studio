"""Exercise sender and recipient through the native Studio exchange worker."""
import json
import os
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "third_party/ostf-sdk/writer-sdk.zip"))
from ostf_sdk import (DraftClipVelocityEdit, DraftVelocityChange, OstfpLimits, inspect_ostfp,
                      replace_ostfp_score_title, write_ostfp_velocity_batch)

host = Path(sys.argv[1]).resolve()
base = root / "tests/fixtures/sdk/direct-clips.ostfp"


def exchange(source, action, dest, *files, error=None):
    before = dest.read_bytes() if dest.exists() else None
    result = subprocess.run([host, "--sdk-exchange", source, sys.executable, action, dest, "unused",
                             "0", "0", *files], capture_output=True, timeout=150)
    if error:
        assert result.returncode != 0 and error in result.stderr, result.stderr
        assert (dest.read_bytes() if dest.exists() else None) == before
    else:
        assert result.returncode == 0, result.stderr
        return dest.read_bytes()


def review(source, database, action, *files, error=None):
    result = subprocess.run([host, "--sdk-review-exchange", source, sys.executable, action, source,
                             database, "0", "0", *files], capture_output=True, timeout=150)
    if error:
        assert result.returncode != 0 and error in result.stderr, result.stderr
    else:
        assert result.returncode == 0, result.stderr
        return result.stdout.decode().strip()


with TemporaryDirectory() as directory:
    folder = Path(directory)
    base_bytes = base.read_bytes()
    limits = OstfpLimits(max_archive_bytes=64 << 20, max_members=1024, max_expanded_bytes=128 << 20)
    project = inspect_ostfp(base_bytes, limits)
    edited = folder / "edited.ostfp"
    edit_bytes = replace_ostfp_score_title(base_bytes, project.original.identify(), "Evening rehearsal", limits).copy_bytes()
    edited.write_bytes(edit_bytes)
    authored, received = folder / "proposal.json", folder / "received.json"
    output, intent_file, damaged = folder / "verified.ostfp", folder / "intent.json", folder / "damaged.json"
    envelope = exchange(base, "propose-title", authored, edited)
    assert exchange(authored, "inspect-proposal", received) == envelope
    payload = json.loads(envelope)["payload"]["proposal"]["value"]
    assert payload["origin"] == "user-authored" and payload["documents"][0]["path"] == project.score_path
    assert "/song/title" in payload["documents"][0]["allowedPointers"]
    assert exchange(authored, "verify-proposal", output, base, edited) == edit_bytes
    exchange(authored, "verify-proposal", output, edited, base, error=b"baseInventory")
    exchange(authored, "verify-proposal", output, base, base, error=b"resultInventory")
    exchange(authored, "verify-proposal", edited, base, edited, error=b"different file")
    exchange(base, "propose-title", authored, base, error=b"same song title")
    bad = json.loads(envelope)
    bad["payload"]["proposal"]["value"]["description"] = "different from the bound proposal"
    damaged.write_text(json.dumps(bad))
    exchange(damaged, "inspect-proposal", output, error=b"SDK.")
    intent = dict(messageId="proposal-message", transactionId="proposal-transaction", idempotencyKey="once",
                  id="proposal-id", origin="user-authored", description="Rename for rehearsal", assets=[],
                  documents=[dict(path=project.score_path, operation="replace", allowedPointers=["/song/title"],
                                  protectedPointers=["/tracks"])])
    intent_file.write_text(json.dumps(intent))
    custom = folder / "custom.json"
    payload = json.loads(exchange(base, "propose-intent", custom, edited, intent_file))["payload"]["proposal"]["value"]
    assert payload["description"] == intent["description"] and payload["documents"][0]["protectedPointers"] == ["/tracks"]
    assert exchange(custom, "verify-proposal", output, base, edited) == edit_bytes
    database = folder / "local-settings" / "review.sqlite3"
    assert review(custom, database, "inspect-proposal") == "unreviewed"
    assert review(custom, database, "verify-proposal", base, edited) == "unreviewed"
    review(custom, database, "approve-proposal", edited, base, error=b"baseInventory")
    assert not database.parent.exists()
    assert review(custom, database, "approve-proposal", base, edited) == "ready"
    # Each invocation opens a fresh host and worker, just as reopening Studio does.
    assert review(custom, database, "inspect-proposal") == "awaiting-host"
    review(custom, database, "approve-proposal", base, base, error=b"resultInventory")
    assert review(custom, database, "approve-proposal", base, edited) == "ready"
    conflict = folder / "conflicting.json"
    intent["description"] = "Another proposal using the retained identifiers"
    intent_file.write_text(json.dumps(intent))
    exchange(base, "propose-intent", conflict, edited, intent_file)
    review(conflict, database, "discard-proposal", error=b"SDK.IDEMPOTENCY_CONFLICT")
    # A different transaction cannot acquire the retained idempotency key either.
    intent["transactionId"] = "other-transaction"
    intent_file.write_text(json.dumps(intent))
    exchange(base, "propose-intent", conflict, edited, intent_file)
    review(conflict, database, "approve-proposal", base, edited, error=b"SDK.IDEMPOTENCY_CONFLICT")
    with ThreadPoolExecutor(max_workers=2) as pool:
        approve = pool.submit(review, custom, database, "approve-proposal", base, edited)
        discard = pool.submit(review, custom, database, "discard-proposal")
        assert approve.result() in ("ready", "discarded")
        assert discard.result() == "discarded"
    assert review(custom, database, "inspect-proposal") == "discarded"
    assert review(custom, database, "approve-proposal", base, edited) == "discarded"
    assert review(custom, database, "discard-proposal") == "discarded"
    assert review(authored, database, "inspect-proposal") == "unreviewed"
    assert review(authored, database, "discard-proposal") == "discarded"
    assert review(custom, folder / "another-user.sqlite3", "inspect-proposal") == "unreviewed"
    damaged_db = folder / "damaged.sqlite3"
    damaged_db.write_bytes(b"not a checkpoint database")
    assert review(custom, damaged_db, "inspect-proposal") == "unavailable"
    assert review(custom, damaged_db, "verify-proposal", base, edited) == "unavailable"
    review(custom, damaged_db, "approve-proposal", base, edited, error=b"database")
    assert damaged_db.read_bytes() == b"not a checkpoint database"
    intent["documents"][0]["allowedPointers"] = ["/timeline"]
    intent_file.write_text(json.dumps(intent))
    exchange(base, "propose-intent", authored, edited, intent_file, error=b"SDK.INVALID_STRUCTURE")
    played = folder / "velocity.ostfp"
    note = DraftVelocityChange("lite.note.1.1", 80, 95)
    change = DraftClipVelocityEdit("lite.melody", "lite.clip.1", [note.note_id], [note])
    played.write_bytes(write_ostfp_velocity_batch(base_bytes, project.original.identify(), limits, [change]).copy_bytes())
    note_path = "/tracks/0/clips/0/notes/0"
    intent.update(id="velocity-edit", messageId="velocity-message", transactionId="velocity-transaction",
                  idempotencyKey="velocity-once", description="Accent the opening note")
    intent["documents"][0].update(allowedPointers=[note_path + "/velocity"], protectedPointers=[note_path + "/id", "/song"])
    intent_file.write_text(json.dumps(intent))
    exchange(base, "propose-intent", custom, played, intent_file)
    assert exchange(custom, "verify-proposal", output, base, played) == played.read_bytes()
    assert base.read_bytes() == base_bytes and edited.read_bytes() == edit_bytes

    if len(sys.argv) > 2:
        studio = Path(sys.argv[2]).resolve()
        for file, expected in ((authored, 0), (damaged, 1), (output, 0)):
            result = subprocess.run([studio, "--startup-smoke", file],
                                    env=dict(os.environ, OSTF_SDK_PYTHON=sys.executable), timeout=150)
            assert result.returncode == expected, (file, result.returncode)
print("Verified proposal authoring, scoped copies, local approval, restart, conflicts and terminal discard.")
