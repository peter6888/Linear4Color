#!/usr/bin/env python3
"""Resumable, explicitly scoped closure audit. Python standard library only."""
import argparse
import fcntl
from collections import Counter
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import time

FORMAT = "L4C_CLOSURE_AUDIT_V1"


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def atomic_text(path, text):
    pending = path.with_name(path.name + ".tmp")
    pending.write_text(text, encoding="utf-8")
    pending.replace(path)


def fields(text):
    return dict(token.split("=", 1) for token in text.split() if "=" in token)


def invoke(command, timeout):
    started = time.monotonic()
    try:
        p = subprocess.run(command, capture_output=True, text=True, timeout=timeout)
        result = {"returncode": p.returncode, "stdout": p.stdout, "stderr": p.stderr}
    except subprocess.TimeoutExpired:
        result = {"timeout": True}
    except OSError as error:
        result = {"error": str(error)}
    result["seconds"] = time.monotonic() - started
    return result


def check_proof(executable, config, proof, timeout, extra_flags=()):
    result = invoke([str(executable), *extra_flags, "--verify", str(config), str(proof)], timeout)

    def timed(info):
        info["verification_seconds"] = result["seconds"]
        profile = fields(result.get("stderr", ""))
        for key in ("proof_read_seconds", "proof_check_seconds"):
            if key in profile:
                try:
                    info[key] = float(profile[key])
                except ValueError:
                    pass
        return info

    if result.get("timeout"):
        return timed({"status": "verification_timeout"})
    if result.get("error"):
        return timed({"status": "error", "error": result["error"]})
    data = fields(result["stdout"])
    try:
        total, covered = int(data["orbits"]), int(data["certified"])
        if result["returncode"] != 0 or not result["stdout"].startswith("verified ") or not 0 <= covered <= total or total == 0:
            raise ValueError("verification rejected")
    except (KeyError, ValueError):
        return timed({"status": "invalid_certificate", "diagnostic": result["stderr"].strip()})
    return timed({"status": "complete" if total == covered else "partial", "orbits": total, "certified": covered,
                  "proof_sha256": sha256(proof)})


def detect_limits(executable, timeout, extra_flags=()):
    result = invoke([str(executable), *extra_flags, "--limits"], min(timeout, 5))
    try:
        data = fields(result["stdout"])
        low, high, vertices = (int(data[k]) for k in ("ring_min", "ring_max", "vertices_max"))
        if result["returncode"] != 0 or not 3 <= low <= high < vertices <= 10000:
            raise ValueError("invalid limits")
        return {"ring_min": low, "ring_max": high, "vertices_max": vertices, "source": "reported"}
    except (KeyError, ValueError):
        # Older binaries have no capability query. Stay within their known cap.
        return {"ring_min": 3, "ring_max": 10, "vertices_max": 64, "source": "legacy_fallback"}


def audit_one(config, output, executable, timeout, resume=False, verify_only=False, limits=None, extra_flags=()):
    started = time.monotonic()
    limits = limits or {"ring_min": 3, "ring_max": 10, "vertices_max": 64}
    row = {"file": config.name, "config_sha256": sha256(config), "generation_seconds": 0.0, "verification_seconds": 0.0}

    def finish():
        row["seconds"] = round(time.monotonic() - started, 6)
        for key in list(row):
            if key.endswith("_seconds"):
                row[key] = round(row[key], 6)
        if sha256(config) != row["config_sha256"]:
            row["status"] = "input_changed"
        return row

    try:
        header = config.read_text().split()
        n, ring = int(header[0]), int(header[1])
        if not 3 <= ring < n <= 10000:
            raise ValueError("invalid configuration header")
        row.update(vertices=n, ring=ring)
    except (ValueError, IndexError, UnicodeError) as error:
        row.update(status="invalid_input", diagnostic=str(error))
        return finish()
    if not limits["ring_min"] <= ring <= limits["ring_max"] or n > limits["vertices_max"]:
        row.update(status="unsupported", diagnostic=f"requires ring {limits['ring_min']}..{limits['ring_max']} and vertices <= {limits['vertices_max']}")
        return finish()
    proof = output / (config.name + ".closure")
    def verified():
        info = check_proof(executable, config, proof, timeout, extra_flags)
        for key in ("verification_seconds", "proof_read_seconds", "proof_check_seconds"):
            if key in info:
                row[key] = row.get(key, 0.0) + info.pop(key)
        return info

    if (resume or verify_only) and proof.is_file():
        checked = verified()
        if verify_only or checked["status"] == "complete":
            row.update(checked, reused=not verify_only, seconds=round(time.monotonic() - started, 6))
            return finish()
        row["cache_status"] = checked["status"]
        row["previous_proof_sha256"] = sha256(proof)
    elif verify_only:
        row.update(status="missing_certificate")
        return finish()
    result = invoke([str(executable), *extra_flags, str(config)], timeout)
    row["generation_seconds"] = result["seconds"]
    if result.get("timeout"):
        row.update(status="search_timeout")
    elif result.get("error"):
        row.update(status="error", diagnostic=result["error"])
    elif result["returncode"] not in (0, 2, 3) or not result["stdout"].startswith("L4C_CLOSURE_V1\n"):
        row.update(status="invalid_input" if result["returncode"] == 1 else "error", diagnostic=result["stderr"].strip())
    else:
        atomic_text(proof, result["stdout"])
        row.update(verified())
        stats = fields(result["stderr"])
        row["search_status"] = stats.get("status", "unreported")
        for key in ("base", "rounds", "nodes", "moves"):
            if key in stats:
                try:
                    row[key] = int(stats[key])
                except ValueError:
                    row[key] = stats[key]
        for key in ("closure_search_seconds", "self_check_seconds"):
            if key in stats:
                try:
                    row[key] = float(stats[key])
                except ValueError:
                    pass
        # Verification, not the search summary, determines complete coverage.
        # A valid incomplete proof still keeps the search's budget distinction.
        if row["status"] == "partial" and result["returncode"] == 2:
            row["status"] = "unknown"
    return finish()


def source_revision(directory):
    result = invoke(["git", "-C", str(directory), "rev-parse", "HEAD"], 5)
    if result.get("returncode") != 0:
        return None
    return result["stdout"].strip()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--executable", type=Path, default=Path("build/l4c_closure"))
    parser.add_argument("--timeout", type=float, default=30, help="wall seconds per search or verification subprocess")
    parser.add_argument("--offset", type=int, default=0, help="skip N sorted matching filenames before applying --limit")
    parser.add_argument("--limit", type=int, help="select only the first N sorted configuration filenames")
    parser.add_argument("--ring-size", type=int, help="select only matching well-formed ring headers before applying --limit")
    parser.add_argument("--experimental-ring12", action="store_true", help="explicitly enable the engine's ring-12 trial mode")
    parser.add_argument("--move-budget", type=int, help="explicit candidate-mask budget per generation subprocess")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--resume", action="store_true", help="reverify complete saved proofs; retry other supported cases")
    mode.add_argument("--verify-only", action="store_true", help="verify saved proofs without any search")
    args = parser.parse_args(argv)
    if args.timeout <= 0 or args.offset < 0 or args.limit is not None and args.limit < 0:
        parser.error("timeout must be positive; offset and limit must be nonnegative")
    if args.ring_size is not None and not 3 <= args.ring_size <= 10000:
        parser.error("ring size must be in 3..10000")
    if args.move_budget is not None and not 0 <= args.move_budget < 2**64:
        parser.error("move budget must be a nonnegative uint64 integer")
    extra_flags = ["--experimental-ring12"] if args.experimental_ring12 else []
    if args.move_budget is not None:
        extra_flags += ["--move-budget", str(args.move_budget)]
    run_started = time.monotonic()
    directory, output, executable = args.directory.resolve(), args.output.resolve(), args.executable.resolve()
    if not directory.is_dir() or not executable.is_file():
        parser.error("configuration directory and executable must exist")
    files = sorted(p for p in directory.glob("*.conf") if p.is_file())
    if not files:
        parser.error("no configuration files")
    matched, filter_invalid = files, []
    if args.ring_size is not None:
        matched = []
        for path in files:
            try:
                tokens = path.read_text().split()
                n, ring = int(tokens[0]), int(tokens[1])
                if not 3 <= ring < n <= 10000:
                    raise ValueError("invalid header")
            except (ValueError, IndexError, UnicodeError):
                filter_invalid.append(path.name)
                continue
            if ring == args.ring_size:
                matched.append(path)
    remaining = matched[args.offset:]
    selected = remaining if args.limit is None else remaining[:args.limit]
    scope = ("all_discovered" if len(selected) == len(files) else "filename_prefix") if args.ring_size is None else ("ring_filter" if len(selected) == len(matched) else "ring_filter_prefix")
    if args.offset:
        scope = "ring_filter_window" if args.ring_size is not None else "filename_window"
    output.mkdir(parents=True, exist_ok=True)
    # POSIX advisory lock: released even when the process is interrupted/killed.
    with (output / ".audit.lock").open("a+") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            parser.error("another audit is using this output directory")
        manifest = output / "manifest.json"
        if manifest.exists():
            try:
                if json.loads(manifest.read_text()).get("format") != FORMAT:
                    raise ValueError("different manifest format")
            except (ValueError, AttributeError):
                parser.error("output contains an unrelated or malformed manifest.json; choose another output directory")
        limits = detect_limits(executable, args.timeout, extra_flags)
        if args.experimental_ring12 and limits["ring_max"] < 12:
            parser.error("executable does not report ring-12 capability; rebuild it before enabling this trial")
        report = {"format": FORMAT, "engine_limits": limits, "started_utc": datetime.now(timezone.utc).isoformat(),
                  "directory": str(directory), "source_commit": source_revision(directory),
                  "executable": str(executable), "tool_sha256": sha256(executable),
                  "audit_script_sha256": sha256(Path(__file__)),
                  "mode": "verify-only" if args.verify_only else "resume" if args.resume else "search",
                  "timeout_seconds": args.timeout, "discovered": len(files), "matched": len(matched), "selected": len(selected),
                  "engine_flags": extra_flags, "filter_ring_size": args.ring_size, "filter_invalid_headers": filter_invalid,
                  "scope": scope, "selection_offset": args.offset, "selection_limit": args.limit,
                  "rows": []}

        def checkpoint():
            report["processed"] = len(report["rows"])
            report["counts"] = dict(sorted(Counter(row["status"] for row in report["rows"]).items()))
            report["elapsed_seconds"] = round(time.monotonic() - run_started, 6)
            report["phase_totals"] = {key: round(sum(row.get(key, 0.0) for row in report["rows"]), 6)
                                      for key in ("generation_seconds", "verification_seconds", "closure_search_seconds", "self_check_seconds", "proof_read_seconds", "proof_check_seconds")}
            report["rings"] = dict(sorted(Counter(str(row.get("ring", "invalid")) for row in report["rows"]).items(), key=lambda p: str(p[0])))
            atomic_text(manifest, json.dumps(report, indent=2, sort_keys=True) + "\n")

        checkpoint()
        print(f"discovered={len(files)} matched={len(matched)} selected={len(selected)} mode={report['mode']}", flush=True)
        try:
            for config in selected:
                row = audit_one(config, output, executable, args.timeout, args.resume, args.verify_only, limits, extra_flags)
                report["rows"].append(row)
                processed = len(report["rows"])
                if row["status"] != "unsupported" or processed % 100 == 0:
                    checkpoint()
                    print(f"processed={processed}/{len(selected)} file={config.name} status={row['status']}"
                          f" seconds={row['seconds']:.3f} generation={row['generation_seconds']:.3f}"
                          f" verification={row['verification_seconds']:.3f}", flush=True)
        except KeyboardInterrupt:
            report["interrupted"] = True
            checkpoint()
            return 130
        report["finished_utc"] = datetime.now(timezone.utc).isoformat()
        checkpoint()
        snapshot = "last_verification.json" if args.verify_only else "last_resume.json" if args.resume else "last_search.json"
        atomic_text(output / snapshot, json.dumps(report, indent=2, sort_keys=True) + "\n")
        print("summary " + " ".join(f"{key}={value}" for key, value in report["counts"].items()), flush=True)
        print(f"elapsed_seconds={report['elapsed_seconds']:.3f}"
              f" generation_seconds={report['phase_totals']['generation_seconds']:.3f}"
              f" verification_seconds={report['phase_totals']['verification_seconds']:.3f}", flush=True)
        print(f"manifest={manifest}", flush=True)
        return 0 if report["counts"].get("complete", 0) == len(selected) else 2


if __name__ == "__main__":
    sys.exit(main())
