"""A2 arm64 inventory. See INVENTORY.md. No module link, installation or launch."""
import argparse
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from contextlib import redirect_stdout
from hashlib import sha256
from pathlib import Path
import io
import json
import os
import re
import subprocess
import sys
import tarfile
import tempfile
from types import SimpleNamespace

ENGINE = '9a60716f21e50d35fa4853d861a6694c535b6311'
AI = '00166b3715e0dd40fb9b91caa3e5bdd9b4685e69'
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import ee
import native_mod
import override_entry
import override_texts as names
import xbuild


def generate(repo, out, work):
    # Read the pinned Git objects, never the caller's working files or old outputs.
    with tempfile.TemporaryFile() as archive:
        subprocess.run(['git', '-C', repo, 'archive', AI, 'scripts/build', 'spec', 'openee64', 'dll'],
                       stdout=archive, check=True)
        archive.seek(0)
        with tarfile.open(fileobj=archive) as tar:
            tar.extractall(work, filter='data')
    os.environ['OPENEE64'] = str(ROOT)
    sys.path.insert(0, str(work / 'scripts/build'))
    import gen_openee64 as gen

    # Exercise the real Layer logic with only its platform inputs adapted.
    gen.BUILD = work
    lib = work / 'exe/lib'
    lib.mkdir(parents=True)
    (lib / 'overridable.json').symlink_to(out / 'overridable.json')
    sys.modules['undname'] = SimpleNamespace(undname=names.itanium_demangled)

    def darwin_labels(text):
        return re.sub(r'__asm__\("(_Z[^"]+\$(?:next|base))"\)', r'__asm__("_\1")', text)

    gen.both_decorations = darwin_labels
    # Same order as gen.main. Record the plain C stop before asking what
    # missing.h would contain if those names were dropped.
    rows = list(gen.tsv('marks.tsv'))
    gen.ROOT_FILE.update({p[1]: p[3] for p in rows if len(p) > 3})
    gen.GAME_API_H[0] = gen.game_api_h()
    layer = gen.Layer()
    layer.make()
    layer.overrides()
    plain = []
    try:
        layer.write()
    except SystemExit as exc:
        if not str(exc).startswith('gen_openee64.py: plain C'):
            raise
        plain = [s.strip() for s in str(exc).splitlines()[1:]]
        layer.dropped.update(plain)
        layer.write()
    return gen, layer, plain


def probe(plat, gen, layer, work, jobs):
    _, sources = native_mod.native_units(gen.MOD)
    errors = {}

    def emit(src, extra=()):
        unit = src.relative_to(gen.MOD).as_posix() if src.is_relative_to(gen.MOD) else 'retry/' + src.name
        cmd = plat.head(src, 'exe', ())
        result = subprocess.run([*cmd, '-gline-tables-only' if src.suffix == '.c' else '-g0', '-S', '-emit-llvm', '-Xclang', '-disable-llvm-passes',
                                 '-ferror-limit=0', *extra, '-o', '-', src], capture_output=True, text=True)
        if result.returncode:
            errors[unit] = re.findall(r'error: (.*)', result.stderr)
            if not errors[unit] or unit.startswith('retry/') or extra:
                sys.exit(f'IR probe failed for {unit}: {result.stderr[-1000:]}')
            return unit, ''
        return unit, result.stdout

    with ThreadPoolExecutor(jobs) as pool:
        texts = dict(pool.map(emit, sources))
    # For diagnostics only, declare unresolved C names. Supply no bodies.
    header = work / 'declarations.h'
    header.write_text('extern int lstrcmpiA(const char*,const char*); extern volatile int g_present_frames; '
                      'extern void Sleep(unsigned int);\n')
    if 'ageofai.c' in errors:
        _, texts['ageofai.c'] = emit(gen.MOD / 'ageofai.c', ['-include', header])
    # Re-run the generator without six invalid accessors to inspect the
    # other functions in the failed files. Do not change the original outputs.
    omit = {'player_stock_at', 'heal_goal_get_dest_z', 'heal_goal_set_dest_z',
            'heal_goal_dest_z_at', 'dialog_back_init', 'ui_dialog_init'}
    for area, entries in layer.items.items():
        layer.items[area] = [item for item in entries if item[0] not in omit]
    original = gen.OUT
    gen.OUT = work / 'retry'
    layer.write()
    gen.OUT = original
    ui = work / 'ui.h'
    ui.write_text('struct ee_ui_dialog; struct ee_ui_dialog_ok;\n')
    for unit in list(errors):
        if unit.startswith('api/gen/'):
            _, texts[unit] = emit(work / 'retry' / Path(unit).name, ['-include', ui])
    if not all(texts.values()):
        sys.exit(f"Incomplete IR probe: {sorted(k for k, text in texts.items() if not text)}")
    return texts, errors


def ir_inventory(texts):
    # Compare lowered C prototypes across translation units too. C linkage
    # does not encode types. Preserve multiplicity in the direct call list.
    defined, declared, labels = {}, {}, {}
    calls = defaultdict(list)
    c = texts['ageofai.c']
    files = dict(re.findall(r'^!(\d+) = !DIFile\(filename: ".*?/dll/([^"]+)"', c, re.M))
    source = {fn: files[num] for fn, num in re.findall(
        r'^!\d+ = distinct !DISubprogram\(name: "(\w+)", .*?file: !(\d+)', c, re.M) if num in files}
    for unit, text in sorted(texts.items()):
        for line in text.splitlines():
            if line.startswith('define '):
                d = override_entry.Definition(line)
                caller = d.name
                defined[caller] = (d.signature(), unit)
            elif line.startswith('declare '):
                signature = re.sub(r'^!dbg !\d+ ', '', line[8:])
                d = override_entry.Definition('define ' + signature + ' {')
                declared[d.name] = d.signature()
            elif line.startswith('@') and '$next' in line:
                match = re.match(r'^@"\\01_([^"]+)\$next" = external global ptr', line)
                if not match:
                    sys.exit('Unexpected Darwin $next declaration')
                labels[match[1]] = unit
            elif ('call ' in line or 'invoke ' in line) and '@' in line:
                match = re.search(r'\b(?:call|invoke)\b.*?@([\w.$]+)\(', line)
                if match:
                    location = source.get(caller, unit) if unit == 'ageofai.c' else unit
                    calls[match[1]].append(f'{location}:{caller}')
    if not any(path.startswith('ai/') for path in source.values()):
        sys.exit('No AI source locations in the C probe')
    return defined, declared, labels, calls


def inventory(plat, gen, texts, errors, plain):
    meta = {e['name']: e for e in plat.marked}
    exports = plat.exported
    if len(meta) != len(plat.marked) or not meta or not exports:
        sys.exit('Empty export set or invalid mark list')
    overrides = set(override_entry.module_scan(texts, plat.marked, exports))
    defined, declared, labels, calls = ir_inventory(texts)
    by_name = defaultdict(list)
    for symbol in sorted(exports | meta.keys()):
        if symbol.startswith('_Z') and '$' not in symbol:
            by_name[names.demangled(symbol)].append(symbol)
    requests = defaultdict(list)
    for installer, target, *_ in gen.tsv('marks.tsv'):
        requests[target].append(installer)

    targets = {}
    wanted = requests.keys() | {names.demangled(n) for n in labels.keys() | overrides}
    for target in sorted(wanted):
        options = by_name[target]
        marked = [n for n in options if n in meta]
        targets[target] = {
            'installers': requests.get(target, []),
            'exports': [names.itanium_demangled(n) for n in options if n in exports],
            'marks': [meta[n] for n in marked],
            'definitions': {n: defined[n] for n in options if n in defined},
            'next': {n: labels[n] for n in labels if names.demangled(n) == target},
        }
    missing = set(re.findall(r'openee64_missing\("(\w+)"', (gen.OUT / 'missing.h').read_text()))
    left = set(re.findall(r'extern "C" int (\w+)\(', (gen.OUT / 'left_out.cpp').read_text()))
    conflicts = {n: [declared[n], defined[n][0]] for n in declared.keys() & defined.keys()
                 if declared[n] != defined[n][0]}
    external = declared.keys() - defined.keys()
    unresolved = {n for n in external - exports if n.startswith('_Z') and not names.is_runtime(n)}
    problems = {
        'plain_c': plain,
        'compile': {k: dict(Counter(v)) for k, v in errors.items()},
        'missing_exports': sorted({n + suffix for n in meta for suffix in ('', '$base')} - exports),
        'unmarked': [k for k, v in targets.items() if not v['marks']],
        'ambiguous_marks': [k for k, v in targets.items() if len(v['marks']) > 1],
        'no_override': sorted(requests.keys() - {names.demangled(n) for n in overrides}),
        'bad_next': sorted(labels.keys() - overrides),
        'missing_next': sorted(overrides - labels.keys()),
        'c_abi': conflicts,
        'external_cpp': sorted(unresolved),
        'external_c': sorted(external.intersection({'player_stock_at', 'lstrcmpiA', 'rd_lean_end', 'Sleep'}) - exports),
    }
    stubs = {'missing': missing, 'left_out': left, 'manual': {'ag_launch', 'patch_formation_slots'}}
    for kind, functions in stubs.items():
        hits = functions & calls.keys()
        ai = {n for n in hits if any(site.startswith('ai/') for site in calls[n])}
        print(kind, len(functions), 'direct targets', len(hits), 'sites', sum(len(calls[n]) for n in hits),
              'from dll/ai', len(ai))
        problems[kind + '_calls'] = {n: calls[n] for n in hits}
    print('overloaded exports', [k for k, v in targets.items() if len(v['exports']) > 1])
    print('marks', len(meta), Counter(e['kind'] for e in meta.values()), 'exports', len(exports))
    installers = [i for ids in requests.values() for i in ids]
    print('table', len(installers), len(set(installers)), len(requests))
    print('overrides', len(overrides), Counter(
        ('generated' if defined[n][1].startswith('api/gen/') else 'hand', meta[n]['kind']) for n in overrides))
    print('labels', len(labels), 'matched', len(overrides & labels.keys()))
    print('cross-unit signatures', len(declared.keys() & defined.keys()))
    print('external functions', len(external), 'in host', len(exports & external))
    print('IR units', len(texts), 'failed first pass', len(errors))
    print('blockers', {k: len(v) for k, v in problems.items() if v})
    return {
        'engine': ENGINE, 'ai': AI, 'targets': targets, 'problems': problems,
        'stubs': {k: sorted(v) for k, v in stubs.items()},
        'not_emitted': sorted(missing - defined.keys()),
        'host_functions': sorted(exports & external),
        'other_externals': sorted(external - exports),
        'direct_calls': {n: calls[n] for n in (declared.keys() | missing | {'ag_launch'}) & calls.keys()},
    }


def probe_hash(out):
    return ''.join(sha256((out / name).read_bytes()).hexdigest() + '\n'
                   for name in ('empire-earth', 'overridable.json'))


def prepare(target, jobs):
    # Stop at the program link, before xbuild starts the AoC and data steps.
    run = xbuild.run

    def link_only(cmd, **kwargs):
        run(cmd, **kwargs)
        if '-o' in cmd and cmd[cmd.index('-o') + 1] == target.out / 'game/empire-earth':
            (target.out / 'game/a2-probe.sha256').write_text(probe_hash(target.out / 'game'))
            sys.exit(0)

    def forbid_module(*args, **kwargs):
        sys.exit('Unexpected module step before link stop')

    native_mod.build = forbid_module
    xbuild.run = link_only
    sys.argv = ['xbuild.py', 'game', '--game', 'ee', '--target', target.name, '-j', str(jobs), '--incremental']
    sys.exit(xbuild.main())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('ai', type=Path, nargs='?')
    parser.add_argument('--prepare', action='store_true')
    parser.add_argument('--check', action='store_true', help='exit 1 on recorded gaps or direct fallbacks')
    parser.add_argument('-j', type=int, default=4)
    args = parser.parse_args()
    subprocess.run(['git', 'diff', '--exit-code', '--quiet', ENGINE, '--', 'src', 'include', 'tools'],
                   check=True, cwd=ROOT)
    ee.set_game('ee')
    names.use_itanium()
    target = xbuild.Target('macos-arm64')
    out = target.out / 'game'
    if out.resolve() != ROOT / 'build/xbuild/macos-arm64/game':
        sys.exit('Use the default xbuild output in an isolated checkout')
    if args.prepare:
        if args.ai or args.check:
            parser.error('--prepare is a separate step')
        prepare(target, args.j)
    if not args.ai:
        parser.error('supply a local Age of AI repository')
    stamp = out / 'a2-probe.sha256'
    if not stamp.is_file() or stamp.read_text() != probe_hash(out):
        sys.exit('Missing or changed arm64 probe. Run --prepare first.')
    arch = subprocess.check_output(['lipo', '-archs', out / 'empire-earth'], text=True).strip()
    if arch != 'arm64':
        sys.exit('Expected an arm64-only export probe')
    digest = sha256((out / 'overridable.json').read_bytes()).hexdigest()
    third = ROOT / 'src/ThirdParty'
    inc = [xbuild.COMPAT, ROOT / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb']
    with tempfile.TemporaryDirectory(dir=ROOT / 'build') as temp:
        work = Path(temp)
        with redirect_stdout(io.StringIO()):
            gen, layer, plain = generate(args.ai, out, work)
            plat = xbuild.posix_module(target, out, gen.MOD, inc, ['-O1'])
            texts, errors = probe(plat, gen, layer, work, args.j)
        result = inventory(plat, gen, texts, errors, plain)
    result['marks_sha256'] = digest
    result['exports_sha256'] = sha256(''.join('_' + n + '\n' for n in sorted(plat.exported)).encode()).hexdigest()
    report = ROOT / 'build/a2-inventory.json'
    report.write_text(json.dumps(result, sort_keys=True, indent=2) + '\n')
    if args.check and any(result['problems'].values()):
        sys.exit('Unresolved A2 bindings. See build/a2-inventory.json')


if __name__ == '__main__':
    main()
