"""Importa in pokeplatinum le abilità ufficiali 124..310 (Gen 5-9) da hg-engine: costanti, nomi, descrizioni.

Stessa numerazione di hg-engine (ufficiale). Rieseguibile: riscrive la coda di generated/abilities.txt dopo
Bad Dreams (123) e le voci 124.. dei banchi ability_names, ability_names_uppercase, ability_descriptions.
La tabella delle abilità nascoste viene scritta da import_species.py.
Uso: python3 -I import_abilities.py
"""
import collections, json, os, sys

sys.path.insert(0, os.path.dirname(__file__))
import hg_parse

PP = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
HG = hg_parse.HG
FIRST_NEW, LAST_OFFICIAL = 124, 310
log = collections.defaultdict(list)

CHARMAP = set()
for _l in open(os.path.join(PP, 'build/tools/msgenc/charmap.txt'), encoding='utf-8'):
    if '=' in _l:
        CHARMAP.add(_l.rstrip('\n').split('=', 1)[1])


def clean(text, where):
    text = text.replace("'", '’').replace('—', '-').replace('–', '-')
    out = []
    for ch in text:
        if ch not in CHARMAP and ch != '\n':
            log['char_replaced'].append(f'{where}: {ch!r}')
            ch = '?'
        out.append(ch)
    return ''.join(out)


def write(path, text):
    full = os.path.join(PP, path)
    if open(full, encoding='utf-8').read() != text:
        open(full, 'w', encoding='utf-8', newline='\n').write(text)


def hg_lines(bank):
    return open(os.path.join(HG, f'data/text/{bank}.txt'), encoding='utf-8').read().split('\n')


def main():
    ids = hg_parse.constants('include/constants/ability.h', 'ABILITY_')
    by_id = {}
    for name, v in ids.items():
        by_id.setdefault(v, name)
    names, descs = hg_lines(720), hg_lines(722)

    consts = open(os.path.join(PP, 'generated/abilities.txt')).read().split()[:FIRST_NEW]
    assert consts[-1] == 'ABILITY_BAD_DREAMS', consts[-1]
    new = []
    for i in range(FIRST_NEW, LAST_OFFICIAL + 1):
        const = by_id[i]
        name = clean(names[i], const)
        desc = clean(descs[i].replace('\\n', '\n'), const)
        if len(name) > 12:
            log['long_name'].append(f'{i} {const}: {name}')
        new.append((const, name, desc))
    write('generated/abilities.txt', '\n'.join(consts + [c for c, _, _ in new]) + '\n')

    for bank, value in (('ability_names', lambda n, d: n),
                        ('ability_names_uppercase', lambda n, d: n.upper()),
                        ('ability_descriptions', lambda n, d: d)):
        path = f'res/text/{bank}.json'
        data = json.load(open(os.path.join(PP, path), encoding='utf-8'))
        msgs = data['messages'][:FIRST_NEW]
        prefix = msgs[0]['id'].rsplit('_', 1)[0]
        for k, (const, name, desc) in enumerate(new, FIRST_NEW):
            parts = value(name, desc).split('\n')
            entry = parts[0] if len(parts) == 1 else [p + '\n' for p in parts[:-1]] + [parts[-1]]
            msgs.append({'id': f'{prefix}_{k:05d}', 'en_US': entry})
        data['messages'] = msgs
        write(path, json.dumps(data, indent=2, ensure_ascii=False) + '\n')

    json.dump(log, open(os.path.join(PP, 'build/import_abilities_log.json'), 'w'), indent=1, ensure_ascii=False)
    print(f'{len(new)} abilità ({FIRST_NEW}-{LAST_OFFICIAL});', {k: len(v) for k, v in log.items()})


if __name__ == '__main__':
    main()
