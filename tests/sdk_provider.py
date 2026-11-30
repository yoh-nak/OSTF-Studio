"""Exercise the installed worker through the native catalogue and Submit entry points."""
import copy
from http.server import BaseHTTPRequestHandler, HTTPServer
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from threading import Thread


root = Path(__file__).resolve().parents[1]
fixtures = root / "tests/fixtures/sdk"
examples = root / "examples/score-interchange"
query, reply = [examples / f"discovery-{kind}.json" for kind in ("request", "reply")]
archive = fixtures / "10-generative-portable-project.ostfp"
submit = fixtures / "11-generation-submit.json"
messages = json.loads((fixtures / "13-generation-exchange.json").read_bytes())["scenarios"][0]["messages"]
assert [json.loads(path.read_bytes()) for path in (query, reply)] == messages[:2]
runs = 0


def check(*args, error=None):
    global runs
    proc = subprocess.run([sys.argv[1], "--sdk-provider", sys.executable, *args],
                          capture_output=True, encoding="utf-8", timeout=135)
    runs += 1
    if error:
        assert proc.returncode != 0 and error in proc.stderr, (args, proc.stderr)
        return
    assert proc.returncode == 0, (args, proc.stderr)
    return json.loads(proc.stdout)


catalogue = check(query, reply)
offer = catalogue["capabilities"][0]["offers"][0]
assert catalogue["coverage"] == "filtered" and offer["operations"] == ["transform"] and offer["modes"] == ["symbolic"]
args = (archive, submit, "resources/request.json")
comparison = check(query, reply, *args)
assert comparison["status"] == "unconfirmed" and comparison["offer"] == offer["id"]
assert [f["pointer"] for f in comparison["findings"]] == ["/prompt/language"]
check(query, reply, archive, submit, "resources/missing.json", error="SDK.")
with TemporaryDirectory() as tmp:
    file = Path(tmp) / "reply.json"
    def write(message):
        file.write_bytes(json.dumps(message).encode())
        return file

    check(query, write(dict(messages[1], inReplyTo="other")), error="SDK.STALE_ARTIFACT")
    check(reply, query, error="SDK.")
    changed = copy.deepcopy(messages[1])
    changed["payload"]["capabilities"][0]["offers"][0]["maxCandidateCount"] = 4
    check(query, write(changed), *args, error="SDK.STALE_ARTIFACT")
    for coverage, status in (("complete", "not-advertised"), ("filtered", "unconfirmed")):
        empty = dict(messages[1], payload={"coverage": coverage, "capabilities": [], "resources": []})
        assert check(query, write(empty), *args)["status"] == status
    changed = json.loads(submit.read_bytes())
    changed["payload"]["requestProject"]["sha256"] = "1" * 64
    check(query, reply, archive, write(changed), args[-1], error="SDK.")
    file.write_bytes(b"x" * ((2 << 20) + 1))
    check(query, file, error="SDK.RESOURCE_LIMIT")


class Provider(BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def do_POST(self):
        data = self.rfile.read(int(self.headers["Content-Length"]))
        envelope = json.loads(data)
        self.server.received.append((self.path, self.headers["Content-Type"], envelope))
        if self.path == "/redirect":
            self.send_response(307)
            self.send_header("Location", "/unexpected")
            self.end_headers()
            return
        payload = json.dumps(dict(messages[1], inReplyTo=envelope["messageId"])).encode()
        if self.path == "/overflow":
            payload = b"x" * ((2 << 20) + 1)
        if self.path == "/stale":
            payload = reply.read_bytes()
        self.send_response(200)
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)


with HTTPServer(("127.0.0.1", 0), Provider) as server:
    server.received = []
    thread = Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        url = f"http://127.0.0.1:{server.server_port}"
        assert check(url + "/discovery?version=1") == catalogue
        check(url + "/redirect", error="HTTP 307")
        check(url + "/stale", error="SDK.STALE_ARTIFACT")
        check(url + "/overflow", error="SDK.RESOURCE_LIMIT")
        check("http://example.invalid/discovery", error="HTTPS")
        check("https://user:password@example.invalid", error="credentials")
    finally:
        server.shutdown()
        thread.join()
    paths = [path for path, _, _ in server.received]
    assert paths == ["/discovery?version=1", "/redirect", "/stale", "/overflow"], paths
    ids = set()
    for _, mime, envelope in server.received:
        message_id = envelope.pop("messageId")
        assert mime == "application/json" and message_id and message_id not in ids
        ids.add(message_id)
        assert envelope == {"protocol": "OSTF-Generation-Exchange", "protocolVersion": "1.1.0",
                            "operation": "capabilitiesRequest", "payload": {}}
print(f"Verified {runs} provider checks and the contents of all {len(paths)} local HTTP requests.")
