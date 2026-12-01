"""Compare and replay a bounded window of a configuration corpus."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor, as_completed
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

from batch_compare_consistency import MAX_PROBE_RING
from compare_consistency import compare, digest


def write_json(path, data):
    with tempfile.NamedTemporaryFile(mode='w', dir=path.parent, delete=False) as output:
        temporary_path = Path(output.name)
        json.dump(data, output, indent=2, sort_keys=True)
        output.write('\n')
    temporary_path.replace(path)


def read_json(path):
    return json.loads(path.read_text())


def comparison_result(configuration, args):
    try:
        result = compare(configuration, args.local_probe, args.upstream_probe,
                         args.timeout, args.pairing_budget, args.node_budget)
    except subprocess.TimeoutExpired:
        return {'status': 'timeout'}
    except subprocess.CalledProcessError as error:
        status = 'probe_error'
        if error.cmd[:1] == [str(args.local_probe)]:
            status = {2: 'unknown', 3: 'resource_limit'}.get(error.returncode, status)
        return {'status': status, 'exit': error.returncode, 'diagnostic': error.stderr[-2000:]}
    except (ValueError, OSError) as error:
        return {'status': 'invalid_output', 'diagnostic': str(error)}

    state_map = ''.join(f'{state} {base} {final}\n'
                        for state, (base, final) in sorted(result['rows'].items()))
    row = {'status': 'equal' if result['equal'] else 'different',
           'states': result['local_states'], 'base': result['base_count'], 'final': result['final_count'],
           'dual_sha256': result['dual_sha256'],
           'canonical_state_map_sha256': hashlib.sha256(state_map.encode('ascii')).hexdigest()}
    if not result['equal']:
        row['differences'] = {key: result[key] for key in ('missing_local', 'missing_upstream', 'different_rows')}
    return row


def replay_result(configuration, args):
    with tempfile.TemporaryDirectory() as directory:
        proof = Path(directory) / 'proof.txt'
        command = [args.certificate_cli, '--certify', configuration]
        if args.pairing_budget is not None:
            command.extend(['--pairing-budget', str(args.pairing_budget)])
        if args.node_budget is not None:
            command.extend(['--node-budget', str(args.node_budget)])
        try:
            with proof.open('wb') as output:
                cert = subprocess.run(command, stdout=output, stderr=subprocess.PIPE,
                                      text=True, timeout=args.timeout)
        except subprocess.TimeoutExpired:
            return {'status': 'certification_timeout'}
        row = {'certification': cert.stderr.strip(), 'certification_exit': cert.returncode}
        try:
            replay = subprocess.run([args.certificate_cli, '--verify', configuration, proof],
                                    capture_output=True, text=True, timeout=args.timeout)
        except subprocess.TimeoutExpired:
            return row | {'status': 'replay_timeout'}
        summary = dict(field.split('=', 1) for field in replay.stdout.split() if '=' in field)
        complete = (cert.returncode == replay.returncode == 0 and summary.get('verified') == 'true'
                    and summary.get('coverage') == 'complete' and summary.get('states') == summary.get('covered'))
        status = 'complete' if complete else 'partial' if replay.returncode == 2 else 'error'
        return row | {'status': status, 'verification': replay.stdout.strip(), 'replay_exit': replay.returncode,
                      'proof_sha256': digest(proof), 'diagnostic': replay.stderr.strip()}


def audit(configuration, args):
    comparison = comparison_result(configuration, args)
    replay = replay_result(configuration, args)
    if comparison['status'] == 'equal' and replay['status'] == 'complete':
        summary = dict(field.split('=', 1) for field in replay['certification'].split() if '=' in field)
        if (summary.get('states'), summary.get('base'), comparison['final']) != (
                str(comparison['states']), str(comparison['base']), comparison['states']):
            replay['status'] = 'inconsistent_with_comparison'
    row = {'file': configuration.name, 'configuration_sha256': digest(configuration),
           'comparison': comparison, 'replay': replay}
    write_json(args.output / (configuration.name + '.json'), row)
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path)
    parser.add_argument('--ring', type=int, required=True)
    parser.add_argument('--offset', type=int, default=0)
    parser.add_argument('--limit', type=int, default=4)
    parser.add_argument('--workers', type=int, default=1)
    parser.add_argument('--timeout', type=float, default=120)
    parser.add_argument('--pairing-budget', type=int)
    parser.add_argument('--node-budget', type=int)
    for option in ('local-probe', 'upstream-probe', 'certificate-cli', 'output'):
        parser.add_argument('--' + option, type=Path, required=True)
    args = parser.parse_args()
    if not 4 <= args.ring <= MAX_PROBE_RING or args.offset < 0 or min(args.limit, args.workers) < 1:
        parser.error('invalid ring or window')
    budgets = (args.pairing_budget, args.node_budget)
    if not 0 < args.timeout < 3600 or any(b is not None and not 0 <= b < 2**64 for b in budgets):
        parser.error('invalid resource limits')
    for name in ('local_probe', 'upstream_probe', 'certificate_cli'):
        setattr(args, name, getattr(args, name).resolve(strict=True))
    corpus = args.directory.resolve(strict=True)
    revision = subprocess.run(['git', '-C', corpus, 'rev-parse', 'HEAD'], capture_output=True, text=True)
    eligible = []
    invalid_headers = []
    for configuration in sorted(corpus.glob('*.conf')):
        try:
            vertices, ring = map(int, configuration.read_text().split(None, 2)[:2])
            if not 3 <= ring < vertices <= 10000:
                raise ValueError('invalid vertex or ring count')
        except (ValueError, UnicodeError):
            invalid_headers.append(configuration.name)
            continue
        if ring == args.ring and ring < vertices <= 64:
            eligible.append(configuration)
    selected = eligible[args.offset:args.offset + args.limit]
    if not selected:
        parser.error('selection is empty')
    manifest = {'corpus_revision': revision.stdout.strip() if revision.returncode == 0 else None,
                'ring': args.ring, 'eligible': len(eligible), 'offset': args.offset,
                'invalid_headers': invalid_headers,
                'selected': {conf.name: digest(conf) for conf in selected},
                'timeout_per_subprocess': args.timeout, 'pairing_budget': args.pairing_budget,
                'runner_sha256': digest(Path(__file__)),
                'comparison_sha256': digest(Path(__file__).with_name('compare_consistency.py')),
                'local_probe_sha256': digest(args.local_probe), 'upstream_probe_sha256': digest(args.upstream_probe),
                'certificate_cli_sha256': digest(args.certificate_cli)}
    if args.node_budget is not None:
        manifest['node_budget'] = args.node_budget
    args.output.mkdir(parents=True, exist_ok=True)
    path = args.output / 'run.json'
    if path.exists():
        if read_json(path) != manifest:
            parser.error('the run manifest does not match this invocation')
    else:
        write_json(path, manifest)
    finished = []
    pending = []
    for conf in selected:
        result = args.output / (conf.name + '.json')
        if not result.exists():
            pending.append(conf)
            continue
        row = read_json(result)
        if row['file'] != conf.name or row['configuration_sha256'] != manifest['selected'][conf.name]:
            parser.error(f'checkpoint for {conf.name} does not match its input')
        finished.append(row)
    with ThreadPoolExecutor(max_workers=args.workers) as workers:
        futures = [workers.submit(audit, conf, args) for conf in pending]
        for future in as_completed(futures):
            row = future.result()
            finished.append(row)
            print(row['file'], row['comparison']['status'], row['replay']['status'], flush=True)
    counts = Counter((row['comparison']['status'], row['replay']['status']) for row in finished)
    print(dict(counts), flush=True)
    return 0 if counts == {('equal', 'complete'): len(selected)} else 2


if __name__ == '__main__':
    raise SystemExit(main())
