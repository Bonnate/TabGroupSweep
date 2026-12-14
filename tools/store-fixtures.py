"""Explicit developer-only fixture driver. Requires Chrome to be closed.

Never prints personal group names/URLs: the test binary only permits writes
to groups bearing the TGS integration prefix. Use a dedicated test account.
The native application does not contain these fixture operations.
"""
import argparse
import json
from pathlib import Path
import shlex
import subprocess
import time
import uuid

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('mode', choices=['seed', 'inspect', 'delete', 'restore', 'cleanup'])
parser.add_argument('--engine', required=True, help='sweep-store-tests executable path')
parser.add_argument('--root', required=True, help='Chrome user data root on target machine')
parser.add_argument('--profile', required=True, help='Default or Profile N')
parser.add_argument('--backups', required=True, help='Dedicated local backup directory')
parser.add_argument('--manifest', default='work/fixture-run.json')
parser.add_argument('--ssh', help='Optional SSH alias for a remote machine')
parser.add_argument('--sync', action='store_true', help='Seed pending sync metadata')
args = parser.parse_args()
path = Path(args.manifest)
if path.exists():
    manifest = json.loads(path.read_text(encoding='utf-8'))
else:
    if args.mode != 'seed':
        parser.error('Seed a new run or supply its existing manifest first')
    manifest = {'run':str(int(time.time()*1000)), 'ids':[str(uuid.uuid4()) for _ in range(6)], 'receipts':{}, 'observations':[]}
ids = manifest['ids']
request = {'root':args.root, 'profile':args.profile, 'backups':args.backups,
           'mode':'delete' if args.mode == 'cleanup' else args.mode,
           'run':manifest['run'], 'ids':ids[:3] if args.mode == 'cleanup' else ids[:2] if args.mode == 'delete' else ids,
           'sync':args.sync}
target = (args.ssh or 'local') + ':' + args.profile
if args.mode == 'restore':
    request['backup'] = manifest['receipts'][target]['id']
command = [args.engine, '--integration']
if args.ssh:
    command = ['ssh', '-o', 'BatchMode=yes', '-o', 'StrictHostKeyChecking=yes', args.ssh,
               shlex.quote(args.engine) + ' --integration']
process = subprocess.run(command, input=json.dumps(request), text=True, encoding='utf-8', capture_output=True)
if process.stderr:
    print(process.stderr)
result = json.loads(process.stdout)
if args.mode == 'restore' and result.get('ok'):
    manifest['ids'] = [result.get('idMap', {}).get(value, value) for value in manifest['ids']]
if args.mode in ['delete', 'cleanup'] and result.get('ok'):
    manifest['receipts'][target] = result['backup']
manifest['observations'].append({'at':int(time.time()*1000), 'target':target, 'mode':args.mode, 'result':result})
path.parent.mkdir(parents=True, exist_ok=True)
path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2), encoding='utf-8')
print(json.dumps(result, ensure_ascii=True, indent=2))
raise SystemExit(0 if result.get('ok') else 1)
