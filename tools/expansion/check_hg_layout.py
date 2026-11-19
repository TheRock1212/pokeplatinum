"""Controlla che le strutture di lotta di Platinum abbiano il layout che si aspetta il motore di hg-engine (lib/hg_engine).

Compila due sonde con i comandi veri della build (build/compile_commands.json): una con quello di battle_lib.c
(header di Platinum), una con quello della libreria hgengine (header di lib/hg_engine, mwcc con -enum min, cioè
esattamente quello che viene linkato), e confronta il DWARF al bit.
- BattleContext/BattleMon contro struct BattleStruct/BattlePokemon: ogni campo con nome di Platinum (padding e parti
  hgEngineTail esclusi) deve stare dentro un campo di hg-engine, o avere inizio e fine su confini di campi di hg-engine;
  le dimensioni totali devono coincidere.
- BattleSystem: i campi che il codice di hg-engine usa devono stare allo stesso bit, con la stessa dimensione, di un
  campo di Platinum (i nomi sono diversi).
Esce con 1 se qualcosa non torna.
Uso (dopo `make`): python3 -I check_hg_layout.py [-v]
"""
import json, os, re, shlex, subprocess, sys, tempfile

sys.path.insert(0, os.path.dirname(__file__))
import dwarf_layout as dl

PP = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
PAIRS = [('BattleContext', 'BattleStruct'), ('BattleMon', 'BattlePokemon')]
SKIP = re.compile(r'padding|hgEngineTail|moveTableVanilla\[1\.\.')
# campi di struct BattleSystem usati da lib/hg_engine (bw->, bsys->, gBattleSystem->)
BATTLESYSTEM_USED = ['bgConfig', 'window', 'msgData', 'msgFormat', 'msgBuffer', 'palette', 'sp', 'opponentData',
                     'maxBattlers', 'bag', 'trainerId', 'ground', 'bg_area', 'pal_area', 'criticalHpMusic',
                     'criticalHpMusicDelay', 'terrain', 'bgId']


def compile_probe(tmp, source_suffix, text, name):
    cmds = json.load(open(f'{PP}/build/compile_commands.json'))
    cmd = next(e['command'] for e in cmds if e['file'].replace('\\', '/').endswith(source_suffix))
    args = shlex.split(cmd)
    args = args[:args.index('-gccdep')]                   # niente dipendenze né output del file vero
    src = f'{PP}/build/{name}_probe.c'
    open(src, 'w').write(text)
    try:
        subprocess.run(args + ['-g', '-o', f'{tmp}/{name}.o', '-c', src], check=True, cwd=f'{PP}/build')
    finally:
        os.remove(src)
    return dl.dies(f'{tmp}/{name}.o')


def pt_probe(tmp):
    return compile_probe(tmp, 'src/battle/battle_lib.c',
                         '#include <nitro.h>\n#include "battle/battle_context.h"\n#include "struct_defs/battle_system.h"\n'
                         'BattleContext gProbeCtx;\nBattleMon gProbeMon;\nBattleSystem gProbeSys;\n', 'pt')


def hg_probe(tmp):
    return compile_probe(tmp, 'lib/hg_engine/src/battle/ability.c',
                         '#include "config.h"\n#include "types.h"\n#include "battle.h"\n'
                         'struct BattleStruct gProbeCtx;\nstruct BattlePokemon gProbeMon;\nstruct BattleSystem gProbeSys;\n', 'hg')


def check_pair(pt, hg, pn, hn):
    ps, hs = dl.find_struct(pt, pn), dl.find_struct(hg, hn)
    psize, hsize = dl.byte_size(pt, ps), dl.byte_size(hg, hs)
    lp, lh = dl.flatten(pt, ps), dl.flatten(hg, hs)
    starts = {s for s, b, p in lh}
    ends = {s + b for s, b, p in lh}
    errors = []
    if psize != hsize:
        errors.append(f'size {psize:#x} != {hsize:#x}')
    for s, b, p in lp:
        if SKIP.search(p):
            continue
        inside = any(hs_ <= s and s + b <= hs_ + hb for hs_, hb, hp in lh)
        aligned = s in starts and s + b in ends
        if not (inside or aligned):
            near = [hp for hs_, hb, hp in lh if hs_ <= s < hs_ + hb]
            errors.append(f'{s // 8:#06x}.{s % 8} {p} ({b} bits) ~ hg {near[0] if near else "nothing"}')
    return f'{pn} ({psize:#x}) vs {hn} ({hsize:#x})', errors


def check_battle_system(pt, hg):
    pm = {(st, bits): nm for nm, st, bits, ct, bf in dl.members(pt, dl.find_struct(pt, 'BattleSystem'))}
    hm = {nm: (st, bits) for nm, st, bits, ct, bf in dl.members(hg, dl.find_struct(hg, 'BattleSystem'))}
    errors = []
    for nm in BATTLESYSTEM_USED:
        st, bits = hm[nm]
        if (st, bits) not in pm:
            errors.append(f'{st // 8:#06x}.{st % 8} {nm} ({bits} bits): no Platinum field there')
    return f'BattleSystem: {len(BATTLESYSTEM_USED)} fields used by hg-engine', errors


def main():
    verbose = '-v' in sys.argv
    with tempfile.TemporaryDirectory() as tmp:
        pt, hg = pt_probe(tmp), hg_probe(tmp)
    bad = 0
    for title, errors in [check_pair(pt, hg, pn, hn) for pn, hn in PAIRS] + [check_battle_system(pt, hg)]:
        print(f'{title}: {"OK" if not errors else f"{len(errors)} mismatches"}')
        for e in errors[: None if verbose else 20]:
            print('   ', e)
        bad += len(errors)
    sys.exit(1 if bad else 0)


main()
