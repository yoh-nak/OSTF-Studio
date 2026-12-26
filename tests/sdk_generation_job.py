"""Exercise Generation Exchange via the same native entry point used by the job dialog."""
import concurrent.futures
from contextlib import closing
import hashlib
from io import BytesIO
import json
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import sqlite3
import subprocess
import sys
import tempfile
import threading
import zipfile


root = Path(__file__).resolve().parents[1]
fixtures = root / "tests/fixtures/sdk"
samples = root / "examples/score-interchange"
sys.path[:0] = [str(root / "third_party/ostf-sdk/writer-sdk.zip"), str(root / "src/ui")]
parent = fixtures / "10-generative-portable-project.ostfp"
submit = fixtures / "11-generation-submit.json"
candidate = fixtures / "12-generation-candidate.ostfp"
scenarios = json.loads((fixtures / "13-generation-exchange.json").read_bytes())["scenarios"]
messages = scenarios[0]["messages"]
receipt = samples / "job-receipt.json"
publication = samples / "job-candidate.json"
terminal = samples / "job-finished.json"
assert [json.loads(p.read_bytes()) for p in (receipt, publication, terminal)] == [messages[i] for i in (3, 6, 8)]

def edit_snapshot(source, changes=None, **fields):
    changes = changes or {}
    output = BytesIO()
    with zipfile.ZipFile(BytesIO(source)) as before, zipfile.ZipFile(output, "w") as after:
        manifest = json.loads(before.read("manifest.json"))
        manifest.update(fields)
        for document in manifest["documents"]:
            if document["path"] in changes:
                document["sha256"] = hashlib.sha256(changes[document["path"]]).hexdigest()
        for name in before.namelist():
            data = json.dumps(manifest).encode() if name == "manifest.json" else changes.get(name, before.read(name))
            after.writestr(name, data)
    return output.getvalue()


def compare_separate_companions(base_bytes, output_bytes):
    from ostf_sdk import inspect_ostfp, OstfpLimits
    from sdk_writer import compare_generation_edits
    limits = OstfpLimits(64 << 20, 1024, 128 << 20)
    base = inspect_ostfp(base_bytes, limits)
    full = inspect_ostfp(output_bytes, limits)
    local = edit_snapshot(base_bytes, {"expression.json": full.read_member("expression.json").copy_bytes()})
    offer = edit_snapshot(base_bytes, {"dsp.json": full.read_member("dsp.json").copy_bytes()})
    offer = inspect_ostfp(offer, limits)
    result, merged = compare_generation_edits(base, offer, local, limits)
    assert result["status"] == "combined", result
    reopened = inspect_ostfp(merged.copy_bytes(), limits)
    for path in full.member_paths:
        if path != "manifest.json":
            assert reopened.read_member(path).identify() == full.read_member(path).identify(), path
    result, kept = compare_generation_edits(base, base, local, limits)
    assert result["status"] == "keep-edits" and kept.copy_bytes() == local
    # Competing project titles require a decision even when every audio member matches.
    other = inspect_ostfp(edit_snapshot(base_bytes, title="Other title"), limits)
    result, merged = compare_generation_edits(base, other, edit_snapshot(local, title="My title"), limits)
    assert result["conflicts"] == ["manifest.json /title"] and merged is None
    result, merged = compare_generation_edits(base, offer, edit_snapshot(local, metadata={"note": "Custom"}), limits)
    assert result["status"] == "review-layout" and merged is None
    # Both projects are valid on their own, but the offered Expression pins the old Production.
    production = base.read_member("production.json")
    new_production = production.copy_bytes() + b"\n"
    old_digest = production.identify().sha256
    new_digest = hashlib.sha256(new_production).hexdigest()
    local_dsp = base.read_member("dsp.json").copy_bytes().replace(old_digest.encode(), new_digest.encode())
    local = edit_snapshot(base_bytes, {"production.json": new_production, "dsp.json": local_dsp})
    expression = json.loads(base.read_member("expression.json").copy_bytes())
    expression["productionSha256"] = old_digest
    pinned_offer = edit_snapshot(base_bytes, {"expression.json": json.dumps(expression).encode()})
    result, merged = compare_generation_edits(base, inspect_ostfp(pinned_offer, limits), local, limits)
    assert result["status"] == "review-dependencies" and "SDK.INVALID_MANIFEST" in result["diagnostic"] and merged is None


def compare_parameters(base_bytes, output_bytes):
    from ostf_sdk import inspect_ostfp, OstfpLimits, SdkError
    from sdk_writer import compare_generation_edits
    limits = OstfpLimits(64 << 20, 1024, 128 << 20)
    base, candidate = (inspect_ostfp(data, limits) for data in (base_bytes, output_bytes))
    local = (samples / "job-saved-edits.ostfp").read_bytes()
    review, merged = compare_generation_edits(base, candidate, local, limits)
    assert review["status"] == "conflict" and merged is None
    assert [(f["label"], f["base"], f["saved"], f["candidate"]) for f in review["parameterConflicts"]] == [
        ("portable-chain / feedback", "0.25", "0.15", "0.2"), ("energy.main @ 30720", "0.75", "0.7", "0.8")]
    # Every choice applies to the exact three files shown. A mix of choices must retain other local edits.
    resolution = {"basis": review["choiceBasis"], "choices": ["saved", "candidate"]}
    report, merged = compare_generation_edits(base, candidate, local, limits, resolution)
    assert report["status"] == "combined"
    assert [f["selected"] for f in report["parameterConflicts"]] == ["0.15", "0.8"]
    reopened = inspect_ostfp(merged.copy_bytes(), limits)
    with zipfile.ZipFile(BytesIO(local)) as saved:
        expr = saved.read("expression.json")
        assert expr.count(b'"value": 0.7\n') == 1
        assert reopened.read_member("expression.json").copy_bytes() == expr.replace(b'"value": 0.7\n', b'"value": 0.8\n')
        for name in saved.namelist():
            if name not in ("expression.json", "manifest.json"):
                assert reopened.read_member(name).copy_bytes() == saved.read(name)
    for changed_file, decisions in ((edit_snapshot(local, title="Later save"), resolution),
                                    (local, dict(resolution, choices=["saved"])),
                                    (local, dict(resolution, choices=["save", "candidate"]))):
        try:
            compare_generation_edits(base, candidate, changed_file, limits, decisions)
        except SdkError as exc:
            assert exc.diagnostic.code == "SDK.STALE_ARTIFACT"
        else:
            raise AssertionError("Invalidated parameter choices produced an output")
    # Reordering nodes (with the same IDs) or moving an expression point needs structural review.
    graph = json.loads(base.read_member("dsp.json").copy_bytes())
    graph["graphs"][0]["nodes"].reverse()
    expression = base.read_member("expression.json").copy_bytes().replace(b'"atTick": 30720', b'"atTick": 30000')
    altered = edit_snapshot(base_bytes, {"dsp.json": json.dumps(graph).encode(), "expression.json": expression})
    report, merged = compare_generation_edits(base, candidate, altered, limits)
    assert merged is None and report["conflicts"] == ["dsp.json", "expression.json"] and "choiceBasis" not in report
    # Equal values with different numeric spellings do not require a choice.
    raw = base.read_member("dsp.json").copy_bytes().replace(b'"gain": 0.25', b'"gain": 0.2000')
    report, merged = compare_generation_edits(base, candidate, edit_snapshot(base_bytes, {"dsp.json": raw}), limits)
    assert report["status"] == "combined" and "parameterConflicts" not in report
    reopened = inspect_ostfp(merged.copy_bytes(), limits)
    assert reopened.read_member("dsp.json").copy_bytes() == raw


class Provider(BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def do_POST(self):
        body = self.rfile.read(int(self.headers["Content-Length"]))
        wire = json.loads(body)
        self.server.posts.append((self.path, body))
        if wire["operation"] == "submit":
            assert body == submit.read_bytes()
            if self.path == "/lost" and sum(p == "/lost" for p, _ in self.server.posts) == 1:
                self.send_error(503)
                return
            reply = dict(messages[12], inReplyTo=wire["messageId"]) if self.path == "/lost" else messages[3]
        elif wire["operation"] == "cancel":
            assert wire["payload"] == {k: messages[9]["payload"][k] for k in ("jobId", "requestSha256")}
            response = scenarios[1]["messages"][1] if self.path == "/cancel" else messages[10]
            reply = dict(response, inReplyTo=wire["messageId"])
        else:
            assert wire["operation"] == "statusRequest"
            cursor = wire["payload"]["afterSequence"]
            assert wire["payload"] == dict(messages[4]["payload"], afterSequence=cursor)
            reply = dict(messages[5 if cursor == 0 else 8], inReplyTo=wire["messageId"])
            if self.path == "/wrong-reply":
                reply["inReplyTo"] = "unrelated"
        if self.path in ("/diagnostic", "/wrong-diagnostic"):
            reply = {"protocol": wire["protocol"], "protocolVersion": wire["protocolVersion"], "operation": "diagnostic",
                     "messageId": "provider-notice", "inReplyTo": wire["messageId"] if self.path == "/diagnostic" else "other",
                     "payload": {"diagnostics": [{"severity": "error", "code": "RESOURCE_UNAVAILABLE", "message": "Parent missing."}]}}
        data = json.dumps(reply).encode()
        self.send_response(200)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)


def exercise(directory, server):
    base = f"http://127.0.0.1:{server.server_port}"
    store = directory / "receipts"

    def run(action, endpoint, *files, original=submit, member="resources/request.json", error=None):
        p = subprocess.run([sys.argv[1], "--sdk-generation-job", sys.executable, store, action, endpoint,
                            parent, original, member, *files], capture_output=True, encoding="utf-8", timeout=150)
        if error:
            assert p.returncode != 0 and error in p.stderr, (action, p.stderr, p.stdout)
            return
        assert p.returncode == 0, (action, p.stderr)
        return json.loads(p.stdout)

    def write(name, value):
        path = directory / name
        path.write_text(json.dumps(value), encoding="utf-8")
        return path

    live = base + "/job"
    run("view", live, error="No saved receipt")
    run("send", live, member="absent", error="SDK.")
    with concurrent.futures.ThreadPoolExecutor(max_workers=2) as executor:
        futures = [executor.submit(run, "send", live) for _ in range(2)]
        assert [f.result()["disposition"] for f in futures] == ["accepted", "accepted"]
    assert sum(p == "/job" for p, _ in server.posts) == 1
    # Existing job databases key receipts by SHA-256 of the entire wire message.
    database, = store.glob("*.sqlite3")
    with closing(sqlite3.connect(database)) as db:
        assert db.execute("SELECT digest FROM job WHERE id=1").fetchone() == (hashlib.sha256(submit.read_bytes()).hexdigest(),)
    assert run("view", live)["sequence"] == 0
    pending = run("candidate", live, publication, candidate)["candidate"]
    assert pending["status"] == "awaiting-job-state" and pending["findings"] == [], pending
    assert not pending["canSaveOutput"]
    destination = directory / "reviewed.ostfp"
    run("candidate", live, publication, candidate, destination, error="SDK.INVALID_ARGUMENT")
    assert not destination.exists()
    assert run("poll", live)["state"] == "running"
    assert run("poll", live)["sequence"] == 3
    assert run("state", live, write("old.json", messages[5]))["state"] == "succeeded"
    assert run("send", live)["state"] == "succeeded"
    assert sum(p == "/job" for p, _ in server.posts) == 3
    verified = run("candidate", live, publication, candidate)["candidate"]
    assert verified["status"] == "listed" and verified["sha256"] == messages[6]["payload"]["resultProject"]["sha256"]
    changes = {change["path"]: change for change in verified["changes"]}
    assert set(changes) == {"dsp.json", "expression.json", "manifest.json"}
    for path, key, before, after in (("dsp.json", "/gain", "0.25", "0.2"), ("expression.json", "/value", "0.75", "0.8")):
        assert any(v["pointer"].endswith(key) and (v["before"], v["after"]) == (before, after)
                   for v in changes[path]["values"])
    assert verified["canSaveOutput"]
    with zipfile.ZipFile(candidate) as carrier:
        snapshot = carrier.read("contexts/output.ostfp")
        base_snapshot = carrier.read("contexts/base.ostfp")
    assert verified["outputSha256"] == hashlib.sha256(snapshot).hexdigest()
    run("candidate", live, publication, candidate, destination)
    assert destination.read_bytes() == snapshot
    compared = directory / "compared.ostfp"
    edited = directory / "my-edits.ostfp"
    def compare(path, *output, error=None):
        return run("compare-edits", live, publication, candidate, path, *output, error=error)
    result = compare(parent, compared)["candidate"]
    assert result["comparison"]["status"] == "use-candidate" and compared.read_bytes() == snapshot
    assert "generation.json" in result["comparison"]["omittedHistory"]
    assert compare(candidate)["candidate"]["comparison"]["status"] == "already-applied"
    edited.write_bytes(edit_snapshot(base_snapshot, title="My mix"))
    result = compare(edited, compared)["candidate"]
    assert result["comparison"]["status"] == "combined" and result["comparison"]["localChanges"] == ["manifest.json"]
    assert result["saveSha256"] == hashlib.sha256(compared.read_bytes()).hexdigest() != result["outputSha256"]
    with zipfile.ZipFile(compared) as merged, zipfile.ZipFile(BytesIO(snapshot)) as offered:
        assert json.loads(merged.read("manifest.json"))["title"] == "My mix"
        for path in offered.namelist():
            if path != "manifest.json":
                assert merged.read(path) == offered.read(path)
    protected = edited.read_bytes()
    compare(edited, edited, error="different file")
    assert edited.read_bytes() == protected
    resaved = directory / "resaved.ostfp"
    resaved.write_bytes(edit_snapshot(base_snapshot, title="My dub"))
    assert resaved.stat().st_size == edited.stat().st_size
    before = compared.read_bytes()
    compare(edited, compared, resaved, error="Compare the candidate again")
    assert compared.read_bytes() == before
    with zipfile.ZipFile(BytesIO(base_snapshot)) as original:
        dsp = original.read("dsp.json")
        expression = original.read("expression.json")
    changed_dsp = dsp.replace(b'"gain": 0.5', b'"gain": 3.75000000000000001e-1')
    changed_expr = expression.replace(b'"value": 0.9', b'"value": 0.85000')
    edited.write_bytes(edit_snapshot(base_snapshot, {"dsp.json": changed_dsp, "expression.json": changed_expr}))
    assert compare(edited, compared)["candidate"]["comparison"]["status"] == "combined"
    with zipfile.ZipFile(compared) as merged:
        assert merged.read("dsp.json") == changed_dsp.replace(b'"gain": 0.25', b'"gain": 0.2')
        assert merged.read("expression.json") == changed_expr.replace(b'"value": 0.75', b'"value": 0.8')
    edited.write_bytes((samples / "job-saved-edits.ostfp").read_bytes())
    result = compare(edited)["candidate"]
    assert len(result["comparison"]["parameterConflicts"]) == 2 and not result["canSaveOutput"]
    before = compared.read_bytes()
    compare(edited, compared, error="SDK.INVALID_ARGUMENT")
    assert compared.read_bytes() == before
    edited.write_bytes(edit_snapshot(base_snapshot, projectId="another-project"))
    result = compare(edited)["candidate"]
    assert result["comparison"]["status"] == "different-project" and not result["canSaveOutput"]
    compare_separate_companions(base_snapshot, snapshot)
    compare_parameters(base_snapshot, snapshot)
    # Use protected inputs in the temp directory so even a regression cannot overwrite a repository fixture.
    candidate_copy = directory / "received.ostfp"
    candidate_copy.write_bytes(candidate.read_bytes())
    run("candidate", live, publication, candidate_copy, candidate_copy, error="different file")
    assert candidate_copy.read_bytes() == candidate.read_bytes()
    changed_sequence = dict(messages[6], payload=dict(messages[6]["payload"], publishedAtSequence=3))
    run("candidate", live, write("revised-publication.json", changed_sequence), candidate, error="SDK.STALE_ARTIFACT")
    assert run("view", live)["checkedArchives"] == [{"id": verified["id"], "sha256": verified["sha256"]}]
    run("candidate", live, publication, parent, error="SDK.")
    wrong_job = dict(messages[6], payload=dict(messages[6]["payload"], jobId="other"))
    run("candidate", live, write("wrong.json", wrong_job), candidate, error="SDK.")
    altered = directory / "reformatted.json"
    altered.write_bytes(submit.read_bytes() + b"\n")
    run("send", live, original=altered, error="SDK.STALE_ARTIFACT")
    assert run("view", live)["candidates"] == messages[8]["payload"]["candidateIds"]
    lost = base + "/lost"
    run("send", lost, error="503")
    run("send", lost, original=altered, error="SDK.STALE_ARTIFACT")
    recovered = run("send", lost)
    assert recovered["disposition"] == "replayed" and recovered["job"] == messages[3]["payload"]["job"]["jobId"]
    assert [body for path, body in server.posts if path == "/lost"] == [submit.read_bytes()] * 2
    broken = base + "/wrong-reply"
    assert run("receipt", broken, receipt)["disposition"] == "accepted"
    run("poll", broken, error="SDK.STALE_ARTIFACT")
    assert run("view", broken)["sequence"] == 0
    for path, reason in (("/diagnostic", "RESOURCE_UNAVAILABLE"), ("/wrong-diagnostic", "SDK.STALE_ARTIFACT")):
        run("receipt", base + path, receipt)
        run("poll", base + path, error=reason)
        assert run("view", base + path)["sequence"] == 0
    cancelling = base + "/cancel"
    run("receipt", cancelling, receipt)
    assert run("poll", cancelling)["sequence"] == 1
    ack = run("cancel", cancelling)
    assert ack["cancellation"] == "requested" and ack["state"] == "running" and ack["cancellationRequested"]
    assert run("view", cancelling)["cancellationRequested"]
    cancelled = write("cancelled.json", scenarios[1]["messages"][2])
    assert run("state", cancelling, cancelled)["state"] == "cancelled"
    assert run("view", cancelling)["state"] == "cancelled"
    assert run("cancel", live)["cancellation"] == "already-terminal"
    offline = ""
    run("receipt", offline, write("mismatch.json", dict(messages[3], inReplyTo="other")), error="SDK.STALE_ARTIFACT")
    assert run("receipt", offline, receipt)["state"] == "queued"
    assert run("state", offline, terminal)["state"] == "succeeded"
    assert run("candidate", offline, publication, candidate)["candidate"]["status"] == "listed"
    rejected = next(m for s in scenarios for m in s["messages"] if m["payload"].get("disposition") == "rejected")
    refusal = write("rejected.json", dict(rejected, inReplyTo=messages[2]["messageId"]))
    rejected_job = run("receipt", "offline-rejected", refusal)
    assert rejected_job["disposition"] == "rejected" and "job" not in rejected_job
    assert rejected_job["diagnostics"][0]["code"] == "RESOURCE_UNAVAILABLE"
    run("state", "offline-rejected", terminal, error="no job")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp, HTTPServer(("127.0.0.1", 0), Provider) as server:
        server.posts = []
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            exercise(Path(tmp), server)
        finally:
            server.shutdown()
            thread.join()
