"""Genera include/battle/hg_engine_layout.h: la parte finale di BattleContext con il layout di hg-engine.

Passo 1 del porting 1:1 di hg-engine: BattleContext di Platinum e struct BattleStruct di hg-engine devono avere lo
stesso layout in memoria, così il codice C di hg-engine potrà lavorare sui dati di Platinum. La parte vanilla
coincide già (stessa base DP/HGSS); dopo il vanilla (battleProgressFlag, 0x3154) hg-engine ha la sua estensione, che
dipende dalla sua configurazione (numero di mosse, code...). Questo script la legge dal DWARF di una sonda compilata con
gli header di hg-engine e scrive:
  - i tipi di hg-engine usati da Platinum (stessi bit, nomi di hg-engine);
  - HG_BATTLE_CONTEXT_TAIL: i campi della lista FIELDS agli offset di hg-engine, padding u8 in mezzo, dimensione
    totale uguale a sizeof(struct BattleStruct).
Rilanciare dopo ogni aggiornamento di hg-engine, poi tools/expansion/check_hg_layout.py dopo la build.
Uso: python3 -I gen_hg_battle_layout.py   (serve arm-none-eabi-gcc; HG_ENGINE come per gli altri script)
"""
import os, subprocess, sys, tempfile

sys.path.insert(0, os.path.dirname(__file__))
import dwarf_layout as dl
import hg_parse

PP = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = f'{PP}/include/battle/hg_engine_layout.h'

# campo di hg-engine -> (nome in Platinum, tipo in Platinum o None per usare il tipo di hg-engine)
FIELDS = {
    'moveTbl': ('moveTable', 'MoveTable'),
    'terrainOverlay': ('terrainOverlay', None),
    'moveConditionsFlags': ('moveConditionsFlags', None),
    'field_condition2': ('fieldConditions2', None),
    'magicRoomCounter': ('magicRoomCounter', None),
    'wonderRoomCounter': ('wonderRoomCounter', None),
}
VANILLA_LAST = 'battle_progress_flag'   # ultimo campo vanilla (bitfield u32 a 0x3154)
BASE_TYPES = {'unsigned char': 'u8', 'char': 'u8', 'signed char': 's8', 'short unsigned int': 'u16', 'short int': 's16',
              'unsigned int': 'u32', 'int': 'int', 'long unsigned int': 'u32', 'long int': 's32', '_Bool': 'u8'}

PROBE = '#include "battle.h"\nstruct BattleStruct gHgLayoutProbe;\n'


def compile_probe(tmp):
    src, obj = f'{tmp}/probe.c', f'{tmp}/probe.o'
    open(src, 'w').write(PROBE)
    subprocess.run(['arm-none-eabi-gcc', '-g', '-mthumb', '-mcpu=arm946e-s', f'-I{hg_parse.HG}/include', '-w', '-c', src, '-o', obj],
                   check=True)
    return dl.dies(obj)


def ctype(nodes, t):
    """Nome C (Platinum) di un tipo semplice o di una struttura di hg-engine."""
    r = dl.resolve(nodes, t)
    n = nodes[r]
    if n['tag'] == 'DW_TAG_base_type':
        return BASE_TYPES[dl.name(n)]
    if n['tag'] == 'DW_TAG_structure_type':
        # nome del typedef (es. TerrainOverlay) se la struttura è anonima
        if dl.name(n):
            return dl.name(n)
        for tt, m in nodes.items():
            if m['tag'] == 'DW_TAG_typedef' and dl._ref(m['attrs'].get('DW_AT_type')) == r:
                return dl.name(m)
    raise ValueError(f'unsupported type {n["tag"]} {dl.name(n)}')


def emit_struct(nodes, t, typename):
    """typedef con gli stessi bit della struttura di hg-engine (bitfield a unità dello stesso tipo, buchi espliciti)."""
    lines, pos, pad = [f'typedef struct {typename} {{'], 0, 0
    for nm, start, bits, mt, bitfield in dl.members(nodes, t):
        base = ctype(nodes, mt)
        if start > pos:
            unit = 8 * dl.byte_size(nodes, mt)
            lines.append(f'    {base} padding{pad} : {start - pos};' if bitfield else f'    u8 padding{pad}[{(start - pos) // 8}];')
            pad += 1
        lines.append(f'    {base} {nm} : {bits};' if bitfield else f'    {base} {nm};')
        pos = start + bits
    size = dl.byte_size(nodes, t) * 8
    if size > pos:
        lines.append(f'    u8 padding{pad} : {size - pos};' if (size - pos) < 8 else f'    u8 padding{pad}[{(size - pos) // 8}];')
    lines.append(f'}} {typename};')
    return '\n'.join(lines)


def main():
    with tempfile.TemporaryDirectory() as tmp:
        nodes = compile_probe(tmp)
    st = dl.find_struct(nodes, 'BattleStruct')
    total = dl.byte_size(nodes, st)
    mem = {nm: (start, bits, mt, bf) for nm, start, bits, mt, bf in dl.members(nodes, st)}
    vstart, vbits = mem[VANILLA_LAST][0], mem[VANILLA_LAST][1]
    tail_start = (vstart // 32 + 1) * 4                 # fine della parola u32 del bitfield
    typedefs, rows, pos, gap = [], [], tail_start, 0
    num_moves = None
    for hg_name in sorted(FIELDS, key=lambda f: mem[f][0]):
        pt_name, pt_type = FIELDS[hg_name]
        start, bits, mt, bf = mem[hg_name]
        off, size = start // 8, bits // 8
        assert not bf and start % 8 == 0 and off >= pos, hg_name
        if off > pos:
            rows.append(f'u8 hgEngineTail{gap}[0x{off - pos:X}];')
            gap += 1
        r = dl.resolve(nodes, mt)
        if nodes[r]['tag'] == 'DW_TAG_array_type':
            n = dl.array_len(nodes, r)
            et = dl._ref(nodes[r]['attrs']['DW_AT_type'])
            if pt_type is None:
                pt_type = ctype(nodes, et)
                if nodes[dl.resolve(nodes, et)]['tag'] == 'DW_TAG_structure_type':
                    typedefs.append(emit_struct(nodes, et, pt_type))
            if hg_name == 'moveTbl':
                num_moves = n
                assert dl.byte_size(nodes, et) == 16, 'struct BattleMove != MoveTable (16 bytes)'
                rows.append(f'{pt_type} {pt_name}[HG_NUM_MOVE_TABLE_ENTRIES];')
            else:
                rows.append(f'{pt_type} {pt_name}[{n}];')
        else:
            if pt_type is None:
                pt_type = ctype(nodes, mt)
                if nodes[r]['tag'] == 'DW_TAG_structure_type':
                    typedefs.append(emit_struct(nodes, mt, pt_type))
            rows.append(f'{pt_type} {pt_name};')
        pos = off + size
    if total > pos:
        rows.append(f'u8 hgEngineTail{gap}[0x{total - pos:X}];')
    tail_macro = ' \\\n'.join('    ' + r for r in rows)
    typedef_text = '\n\n'.join(typedefs)
    commit = subprocess.run(['git', '-C', hg_parse.HG, 'rev-parse', '--short', 'HEAD'], capture_output=True, text=True).stdout.strip()
    text = f'''// Generated by tools/expansion/gen_hg_battle_layout.py from hg-engine {commit}. Do not edit.
// BattleContext must have the same memory layout as hg-engine's struct BattleStruct (step 1 of porting hg-engine's
// battle engine 1:1). The vanilla part is shared; this is hg-engine's extension, with the fields Platinum uses at
// hg-engine's offsets. Check with tools/expansion/check_hg_layout.py after building.
#ifndef POKEPLATINUM_BATTLE_HG_ENGINE_LAYOUT_H
#define POKEPLATINUM_BATTLE_HG_ENGINE_LAYOUT_H

#define HG_BATTLE_TAIL_START      0x{tail_start:X}
#define HG_BATTLE_STRUCT_SIZE     0x{total:X}
#define HG_NUM_MOVE_TABLE_ENTRIES {num_moves}

{typedef_text}

#define HG_BATTLE_CONTEXT_TAIL \\
{tail_macro}

#endif // POKEPLATINUM_BATTLE_HG_ENGINE_LAYOUT_H
'''
    open(OUT, 'w', newline='\n').write(text)
    print(f'{os.path.relpath(OUT, PP)}: tail 0x{tail_start:X}-0x{total:X}, {num_moves} move table entries, {len(FIELDS)} fields')


main()
