"""Controlla che BattleContext/BattleMon di Platinum abbiano lo stesso layout di struct BattleStruct/BattlePokemon di hg-engine.

Compila due sonde: una con il compilatore e i flag veri di pokeplatinum (da build/compile_commands.json), una con gli
header di hg-engine (arm-none-eabi-gcc), e confronta il DWARF al bit. Ogni campo con nome di Platinum (i padding e le
parti hgEngineTail sono esclusi) deve stare dentro un campo di hg-engine, o avere inizio e fine su confini di campi di
hg-engine. Le dimensioni totali devono coincidere. Esce con 1 se qualcosa non torna.
Uso (dopo `make`): python3 -I check_hg_layout.py [-v]
"""
import json, os, re, shlex, subprocess, sys, tempfile

sys.path.insert(0, os.path.dirname(__file__))
import dwarf_layout as dl
import hg_parse

PP = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
PAIRS = [('BattleContext', 'BattleStruct'), ('BattleMon', 'BattlePokemon')]
SKIP = re.compile(r'padding|hgEngineTail|moveTableVanilla\[1\.\.')


def pt_probe(tmp):
    cmds = json.load(open(f'{PP}/build/compile_commands.json'))
    cmd = next(e['command'] for e in cmds if e['file'].endswith('src/battle/battle_lib.c'))
    args = shlex.split(cmd)
    args = args[:args.index('-gccdep')]                   # niente dipendenze né output del file vero
    src = f'{PP}/build/hg_layout_probe.c'
    open(src, 'w').write('#include <nitro.h>\n#include "battle/battle_context.h"\nBattleContext gProbeCtx;\nBattleMon gProbeMon;\n')
    try:
        subprocess.run(args + ['-g', '-o', f'{tmp}/pt.o', '-c', src], check=True, cwd=f'{PP}/build')
    finally:
        os.remove(src)
    return dl.dies(f'{tmp}/pt.o')


def hg_probe(tmp):
    open(f'{tmp}/hg.c', 'w').write('#include "battle.h"\nstruct BattleStruct gProbeCtx;\nstruct BattlePokemon gProbeMon;\n')
    subprocess.run(['arm-none-eabi-gcc', '-g', '-mthumb', '-mcpu=arm946e-s', f'-I{hg_parse.HG}/include', '-w', '-c',
                    f'{tmp}/hg.c', '-o', f'{tmp}/hg.o'], check=True)
    return dl.dies(f'{tmp}/hg.o')


def main():
    verbose = '-v' in sys.argv
    with tempfile.TemporaryDirectory() as tmp:
        pt, hg = pt_probe(tmp), hg_probe(tmp)
    bad = 0
    for pn, hn in PAIRS:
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
        print(f'{pn} ({psize:#x}) vs {hn} ({hsize:#x}): {"OK" if not errors else f"{len(errors)} mismatches"}')
        for e in errors[: None if verbose else 20]:
            print('   ', e)
        bad += len(errors)
    sys.exit(1 if bad else 0)


main()
