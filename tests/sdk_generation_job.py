"""Exercise Generation Exchange via the same native entry point used by the job dialog."""
import concurrent.futures
import hashlib
import json
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import zipfile


root = Path(__file__).resolve().parents[1]
fixtures = root / "tests/fixtures/sdk"
samples = root / "examples/score-interchange"
parent = fixtures / "10-generative-portable-project.ostfp"
submit = fixtures / "11-generation-submit.json"
candidate = fixtures / "12-generation-candidate.ostfp"
scenarios = json.loads((fixtures / "13-generation-exchange.json").read_bytes())["scenarios"]
messages = scenarios[0]["messages"]
receipt = samples / "job-receipt.json"
publication = samples / "job-candidate.json"
terminal = samples / "job-finished.json"
assert [json.loads(p.read_bytes()) for p in (receipt, publication, terminal)] == [messages[i] for i in (3, 6, 8)]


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
    assert verified["outputSha256"] == hashlib.sha256(snapshot).hexdigest()
    run("candidate", live, publication, candidate, destination)
    assert destination.read_bytes() == snapshot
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


with tempfile.TemporaryDirectory() as tmp, HTTPServer(("127.0.0.1", 0), Provider) as server:
    server.posts = []
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        exercise(Path(tmp), server)
    finally:
        server.shutdown()
        thread.join()
