"""Compare shared and revision-1 VST3 replies with the independent Windows SDK host."""

import argparse
import json
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory


def output_field(output, label):
    prefix = label.encode() + b": "
    matches = [line[len(prefix):] for line in output.splitlines() if line.startswith(prefix)]
    if len(matches) != 1:
        raise ValueError(f"Expected one {label} in the SDK host output")
    return matches[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("upstream", "probe", "plugins"):
        parser.add_argument("--" + arg, required=True, type=Path)
    args = parser.parse_args()
    sys.path.insert(0, str(args.upstream.resolve() / "sdk/python/src"))
    from ostf_sdk import encode_draft_tool_proposal_request, parse_draft_tool_description

    notes = [{"noteId": "n1", "before": 60}, {"noteId": "n2", "before": None}]
    harmony = {"ppq": 960, "startTick": 0, "endTick": 960, "scales": [], "chords": [
        {"id": "c", "start": 0, "duration": 960, "label": "G7", "root": {"step": "G", "alter": 0},
         "intervals": [0, 4, 7, 10]}]}
    cases = [
        ("Velocity Shaper", "edit-note-velocity", "note-selection", notes, "--velocity-proposal", "proposal"),
        ("Velocity Range", "edit-note-velocity", "note-selection", notes, "--velocity-proposal", "proposal"),
        ("Scale Editor", "edit-scale", "harmony-range", harmony, "--scale-context", "scale proposal"),
        ("Note Split", "split-notes", "note-selection", [{"noteId": "n1", "startTick": 120, "endTick": 360}],
         "--note-split-selection", "note split proposal"),
    ]
    with TemporaryDirectory() as folder:
        request_file = Path(folder) / "request.json"
        input_file = Path(folder) / "input.json"
        for name, operation, target, selection, legacy_option, label in cases:
            bundle = f"OSTF {name}.vst3"
            binary = args.plugins.resolve() / bundle / "Contents/x86_64-win" / bundle
            probe = [args.probe.resolve(), binary]
            discovery = subprocess.check_output(probe)
            tool = parse_draft_tool_description(output_field(discovery, "OSTF Tools descriptor"))
            host = {"revisions": [1], "operations": [
                {"operation": operation, "target": target, "requiredHostFeatures": []}]}
            payload = json.dumps(selection, separators=(",", ":")).encode()
            request = encode_draft_tool_proposal_request(host, tool, target, {"edit-transaction"}, operation, payload)
            input_file.write_bytes(payload)
            request_file.write_bytes(request)
            options = [legacy_option] if legacy_option == "--velocity-proposal" else [legacy_option, input_file]
            if operation == "edit-note-velocity":
                state = b"[70,100]"
                if name == "Velocity Shaper":
                    xml = b'<BeatVelocity><PARAM id="selection-offset" value="10.0"/></BeatVelocity>'
                    state = struct.pack("<II", 0x21324356, len(xml)) + xml + b"\0"
                state_file = Path(folder) / "velocity.state"
                state_file.write_bytes(state)
                options += ["--class-id", output_field(discovery, "OSTF Tools class ID").decode(), "--state", state_file]
            output = subprocess.check_output([*probe, *options, "--proposal-request", request_file])
            shared = json.loads(output_field(output, "OSTF Tools shared proposal"))
            legacy = json.loads(output_field(output, "OSTF Tools " + label))
            if shared != legacy or not isinstance(shared, list) or not shared:
                raise ValueError(f"{name} returned an unexpected shared proposal")
            if operation == "edit-note-velocity" and shared != [{"noteId": "n1", "before": 60, "after": 70}]:
                raise ValueError(f"{name} did not apply the restored settings")
            print(f"{name}: shared and legacy proposals match ({len(shared)} rows)")


if __name__ == "__main__":
    main()
