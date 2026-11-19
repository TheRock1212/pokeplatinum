"""Layout delle strutture C dal DWARF (testo di `arm-none-eabi-readelf --debug-dump=info`).

Funziona sia con gcc (hg-engine, DW_AT_data_bit_offset) sia con mwcc (pokeplatinum, DWARF 2: DW_AT_bit_offset dal
bit più significativo dell'unità). Le posizioni sono in bit dall'inizio della struttura.
Usato da gen_hg_battle_layout.py e check_hg_layout.py.
"""
import re, subprocess


def dies(obj):
    out = subprocess.run(['arm-none-eabi-readelf', '--debug-dump=info', obj], capture_output=True, text=True, check=True).stdout
    nodes, stack, cur = {}, [], None
    for line in out.split('\n'):
        m = re.match(r'\s*<(\d+)><([0-9a-f]+)>: Abbrev Number: \d+ \((\w+)\)', line)
        if m:
            depth, off, tag = int(m.group(1)), int(m.group(2), 16), m.group(3)
            cur = {'tag': tag, 'off': off, 'attrs': {}, 'children': []}
            nodes[off] = cur
            del stack[depth:]
            if stack:
                stack[-1]['children'].append(cur)
            stack.append(cur)
            continue
        m = re.match(r'\s*<[0-9a-f]+>\s+(DW_AT_\w+)\s*:\s*(.*)', line)
        if m and cur is not None:
            cur['attrs'][m.group(1)] = m.group(2).strip()
    return nodes


def _ref(v):
    m = re.search(r'<0x([0-9a-f]+)>', v or '')
    return int(m.group(1), 16) if m else None


def _num(v):
    return int(v.split()[0], 0)


def name(n):
    return n['attrs'].get('DW_AT_name', '').split(': ')[-1].strip()


def _member_off(n):
    v = n['attrs'].get('DW_AT_data_member_location', '0')
    m = re.search(r'DW_OP_(?:plus_uconst|const\w*): (\d+)', v)
    if m:
        return int(m.group(1))
    m = re.match(r'(\d+)', v)
    return int(m.group(1)) if m else 0


def resolve(nodes, t):
    while t is not None and nodes[t]['tag'] in ('DW_TAG_typedef', 'DW_TAG_const_type', 'DW_TAG_volatile_type'):
        t = _ref(nodes[t]['attrs'].get('DW_AT_type'))
    return t


def array_len(nodes, t):
    total = 1
    for c in nodes[t]['children']:
        if c['tag'] == 'DW_TAG_subrange_type':
            if 'DW_AT_upper_bound' in c['attrs']:
                total *= _num(c['attrs']['DW_AT_upper_bound']) + 1
            elif 'DW_AT_count' in c['attrs']:
                total *= _num(c['attrs']['DW_AT_count'])
    return total


def byte_size(nodes, t):
    t = resolve(nodes, t)
    if t is None:
        return 0
    n = nodes[t]
    if 'DW_AT_byte_size' in n['attrs']:
        return _num(n['attrs']['DW_AT_byte_size'])
    if n['tag'] == 'DW_TAG_array_type':
        return byte_size(nodes, _ref(n['attrs']['DW_AT_type'])) * array_len(nodes, t)
    if n['tag'] == 'DW_TAG_pointer_type':
        return 4
    return 0


def find_struct(nodes, struct):
    for t, n in nodes.items():
        if n['tag'] == 'DW_TAG_structure_type' and name(n) == struct and n['children']:
            return t
    raise KeyError(struct)


def members(nodes, t):
    """Membri diretti di una struttura: (nome, bit iniziale, bit di lunghezza, tipo, è_bitfield)."""
    out = []
    for c in nodes[resolve(nodes, t)]['children']:
        if c['tag'] != 'DW_TAG_member':
            continue
        ct = _ref(c['attrs'].get('DW_AT_type'))
        o = _member_off(c)
        if 'DW_AT_bit_size' in c['attrs']:
            bits = _num(c['attrs']['DW_AT_bit_size'])
            if 'DW_AT_data_bit_offset' in c['attrs']:
                start = _num(c['attrs']['DW_AT_data_bit_offset'])
            else:
                unit = _num(c['attrs'].get('DW_AT_byte_size', str(byte_size(nodes, ct))))
                start = o * 8 + unit * 8 - _num(c['attrs']['DW_AT_bit_offset']) - bits
            out.append((name(c), start, bits, ct, True))
        else:
            out.append((name(c), o * 8, byte_size(nodes, ct) * 8, ct, False))
    return out


def flatten(nodes, t, base=0, path=''):
    """Campi foglia (bit iniziale, bit, percorso); array: elemento 0 espanso più il resto in blocco."""
    out = []
    n = nodes[resolve(nodes, t)]
    if n['tag'] in ('DW_TAG_structure_type', 'DW_TAG_union_type'):
        for nm, start, bits, ct, bitfield in members(nodes, t):
            p = f'{path}.{nm}' if path else nm
            if bitfield:
                out.append((base + start, bits, p))
            else:
                out.extend(flatten(nodes, ct, base + start, p))
    elif n['tag'] == 'DW_TAG_array_type':
        rt = resolve(nodes, t)
        et = _ref(n['attrs']['DW_AT_type'])
        ln, es = array_len(nodes, rt), byte_size(nodes, et) * 8
        inner = flatten(nodes, et, base, f'{path}[0]')
        if len(inner) <= 1 or ln == 1:
            out.append((base, es * ln, f'{path}[{ln}]'))
        else:
            out.extend(inner)
            out.append((base + es, es * (ln - 1), f'{path}[1..{ln - 1}]'))
    else:
        out.append((base, byte_size(nodes, t) * 8, path))
    return out
