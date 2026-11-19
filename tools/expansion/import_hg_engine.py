"""Copia il motore di lotta di hg-engine in lib/hg_engine (porting 1:1, passo 2).

I file C del motore (CORE) e gli header che includono vengono copiati così come sono, con le sole modifiche in
TRANSFORMS (layout di Platinum dove differisce da HGSS). lib/hg_engine/meson.build li compila con mwcc in una
libreria a parte (enum corti come arm-none-eabi-gcc, niente __attribute__), messa nell'overlay hg_battle.
Le funzioni della ROM di HGSS che il codice chiama sono fornite da src/battle/hg_engine_shims.c.
Rilanciare dopo ogni aggiornamento di hg-engine.
Uso: python3 -I import_hg_engine.py   (serve arm-none-eabi-gcc; HG_ENGINE come per gli altri script)
"""
import os, re, shutil, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
import hg_parse

PP = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
HG = hg_parse.HG
OUT = f'{PP}/lib/hg_engine'

# Il motore: niente interfaccia (battle_input, battle_display, anim), menu squadra, evoluzioni, scambi, mosse uovo,
# banco di prova: Platinum ha i suoi.
CORE = [
    'battle/ability.c', 'battle/ai.c', 'battle/battle_calc_damage.c', 'battle/battle_controller_player.c',
    'battle/battle_item.c', 'battle/battle_pokemon.c', 'battle/battle_script_commands.c', 'battle/battle_start.c',
    'battle/mega.c', 'battle/other_battle_calculators.c', 'battle/weather.c',
    'individual/BattleController_BeforeMove.c', 'individual/BattleController_MoveEnd.c',
    'individual/BattleFormChangeCheck.c', 'individual/BattleSystem_BufferMessage.c', 'individual/CalcBaseDamage.c',
    'individual/CalculateBallShakes.c', 'individual/CheckDefenderItemEffectOnHit.c',
    'individual/MoveHitDefenderAbilityCheck.c', 'individual/ServerBeforeAct.c', 'individual/ServerDoPostMoveEffects.c',
    'individual/ServerFieldConditionCheck.c', 'individual/ServerHPCalc.c', 'individual/SwitchInAbilityCheck.c',
    'individual/btl_scr_cmd_33_statbuffchange.c',
]

# Platinum's BattleSystem has HGSS's layout up to 0x228; after that the same fields follow, 0x30 bytes later
# (Platinum's ability popup fields). hg-engine only uses the bitfield byte (0x23FF in HGSS, 0x242F in Platinum)
# and terrain/bgId after it. tools/expansion/check_hg_layout.py checks these offsets.
PT_BATTLESYSTEM_FLAGS_BYTE = 0x242F
# Nomi di hg-engine che in Platinum sono già usati per altro: sqrt è la radice intera di hg-engine (u32), non quella
# della libreria C. In pokeplatinum/support.c.
SYMBOL_RENAMES = {'sqrt': 'HgSqrt'}
# file -> [(testo, sostituzione, occorrenze attese)]. Ogni modifica è marcata "pokeplatinum:".
TRANSFORMS = {
    'include/battle.h': [
        ('    u8 padding[0x2400 - 0x2229];\n',
         f'    u8 padding[0x{PT_BATTLESYSTEM_FLAGS_BYTE:X} - 0x2228]; // pokeplatinum: Platinum\'s BattleSystem layout\n', 1),
        # HGSS's controller has one more command than Platinum's, the Bug-Catching Contest ball (21): the commands
        # after it are one lower in Platinum.
        ('    CONTROLLER_COMMAND_CATCHING_CONSTEST_THROW_BALL,\n', '', 1),
        ('    CONTROLLER_COMMAND_MAX\n} ControllerCommand;',
         '    CONTROLLER_COMMAND_MAX,\n'
         '    CONTROLLER_COMMAND_CATCHING_CONSTEST_THROW_BALL = 0xFF, // pokeplatinum: not in Platinum\n'
         '} ControllerCommand;', 1),
    ],
    # Platinum's own BattleContext_Main runs Platinum's controller
    'include/battle_controller_player.h': [
        ('BOOL LONG_CALL BattleContext_Main(', 'BOOL LONG_CALL HgBattleContext_Main(', 1),
        # tabelle di Platinum, esposte come puntatori (tools/expansion/gen_hg_engine_shims.py)
        ('extern const ControllerFunction sPlayerBattleCommands[];',
         'extern const ControllerFunction *const sPlayerBattleCommands; // pokeplatinum', 1),
    ],
    'src/battle/battle_controller_player.c': [
        ('BOOL LONG_CALL BattleContext_Main(', 'BOOL LONG_CALL HgBattleContext_Main(', 1),
    ],
    'src/battle/battle_script_commands.c': [
        ('extern const btl_scr_cmd_func BattleScriptCmdTable[];',
         'extern const btl_scr_cmd_func *const BattleScriptCmdTable; // pokeplatinum', 1),
        ('extern u32 BallToSpaIDs[][3];', 'extern u32 (*const BallToSpaIDs)[3]; // pokeplatinum', 1),
        ('extern const u16 sPickupTable1[18];', 'extern const u16 *const sPickupTable1; // pokeplatinum', 1),
        ('extern const u16 sPickupTable2[11];', 'extern const u16 *const sPickupTable2; // pokeplatinum', 1),
        ('extern const u8 sPickupWeightTable[9];', 'extern const u8 *const sPickupWeightTable; // pokeplatinum', 1),
        ('extern const u8 sHoneyGatherChanceTable[10];', 'extern const u8 *const sHoneyGatherChanceTable; // pokeplatinum', 1),
    ],
    'src/individual/CalculateBallShakes.c': [
        ('extern u8 gSafariBallRateTable[13][2];', 'extern const u8 (*const gSafariBallRateTable)[2]; // pokeplatinum', 1),
    ],
}


def controller_commands():
    """Nomi dei comandi del controller di hg-engine, per valore (HGSS)."""
    text = open(f'{HG}/include/battle.h', encoding='utf-8', errors='surrogateescape').read()
    body = re.search(r'typedef enum ControllerCommand \{(.*?)\} ControllerCommand;', text, re.S).group(1)
    names = re.findall(r'\b(CONTROLLER_COMMAND_\w+)', body)
    assert names[21] == 'CONTROLLER_COMMAND_CATCHING_CONSTEST_THROW_BALL', names[21]
    return names


def numeric_commands(text, names):
    """server_seq_no = <numero HGSS> -> nome del comando, che dopo TRANSFORMS ha il valore di Platinum."""
    def repl(m):
        name = names[int(m.group(2))]
        assert name != 'CONTROLLER_COMMAND_CATCHING_CONSTEST_THROW_BALL'
        return f'{m.group(1)}{name}'  # mwcc rejects a /* comment */ right before the ';'
    return re.sub(r'(\bserver_seq_no\s*=\s*)(\d+)\b', repl, text)


def entry_points():
    """Funzioni del motore agganciate in HGSS (file hooks di hg-engine) e definite nei file copiati."""
    defined, hooks = set(), []
    for c in CORE:
        # preprocessed (#if), only the lines of the file itself
        pre = subprocess.run(['arm-none-eabi-gcc', '-E', '-Iinclude', f'src/{c}'], cwd=HG, capture_output=True, text=True,
                             check=True, errors='surrogateescape').stdout
        own, text = False, []
        for line in pre.split('\n'):
            m = re.match(r'# \d+ "([^"]+)"', line)
            if m:
                own = os.path.normpath(m.group(1)) == os.path.normpath(f'src/{c}')
            elif own:
                text.append(line)
        text = '\n'.join(text)
        text = re.sub(r'__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)', '', text)
        funcs = re.findall(r'^((?:static\s+)?)[A-Za-z_][\w \*]*?\b(\w+)\s*\([^;{]*\)\s*\{', text, re.M)
        defined.update(name for st, name in funcs)
        # src/individual/X.c is linked by hg-engine in place of HGSS's code at its own address (linker/X.ld): its
        # global functions are entered from HGSS
        if c.startswith('individual/'):
            hooks += [name for st, name in funcs if not st and name not in hooks]
    for line in open(f'{HG}/hooks', encoding='utf-8', errors='surrogateescape'):
        f = line.split()
        if len(f) >= 3 and not f[0].startswith('#') and f[1] in defined and f[1] not in hooks:
            hooks.append(f[1])
    return [SYMBOL_RENAMES.get(h, h) for h in hooks]


def write_entry_points(commit):
    names = entry_points()
    decls = ''.join(f'extern void {n}(void);\n' for n in names)
    table = ''.join(f'    {n},\n' for n in names)
    open(f'{OUT}/entry_points.c', 'w', newline='\n').write(f'''// Generated by tools/expansion/import_hg_engine.py from hg-engine {commit}. Do not edit.
// The functions hg-engine hooks into HGSS (its hooks file) that are in lib/hg_engine: how the battle engine is entered.
// Not called yet. The table is kept by the linker (-force_active in meson.build), so the whole engine is linked into
// the hg_battle overlay and every symbol it needs must resolve.
{decls}
void (*const gHgEngineEntryPoints[])(void) = {{
{table}}};
''')
    return len(names)


def headers():
    deps = set()
    for c in CORE:
        out = subprocess.run(['arm-none-eabi-gcc', '-Iinclude', '-MM', f'src/{c}'], cwd=HG, capture_output=True,
                             text=True, check=True).stdout
        # relative includes (src/battle/../../include/...) too
        deps.update(p for p in map(os.path.normpath, out.replace('\\\n', ' ').split()) if p.startswith('include/'))
    return sorted(deps)


def copy(rel, dst):
    text = open(f'{HG}/{rel}', encoding='utf-8', errors='surrogateescape', newline='').read()
    nl = '\r\n' if '\r\n' in text else '\n'
    for old, new, count in TRANSFORMS.get(rel, []):
        old, new = old.replace('\n', nl), new.replace('\n', nl)
        assert text.count(old) == count, (rel, old, text.count(old))
        text = text.replace(old, new)
    if rel.startswith('src/'):
        text = numeric_commands(text, COMMANDS)
    for old, new in SYMBOL_RENAMES.items():
        text = re.sub(rf'\b{old}\b', new, text)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    open(dst, 'w', encoding='utf-8', errors='surrogateescape', newline='').write(text)


def main():
    global COMMANDS
    COMMANDS = controller_commands()
    for d in ('src', 'include'):
        shutil.rmtree(f'{OUT}/{d}', ignore_errors=True)
    hdrs = headers()
    for h in hdrs:
        copy(h, f'{OUT}/{h}')
    for c in CORE:
        copy(f'src/{c}', f'{OUT}/src/{c}')
    for rel in TRANSFORMS:
        assert rel in hdrs or rel[4:] in CORE, rel
    commit = subprocess.run(['git', '-C', HG, 'rev-parse', '--short', 'HEAD'], capture_output=True, text=True).stdout.strip()
    srcs = ',\n'.join(f"    'src/{c}'" for c in CORE)
    open(f'{OUT}/meson.build', 'w', newline='\n').write(f'''# Generated by tools/expansion/import_hg_engine.py from hg-engine {commit}. Do not edit.
# hg-engine's battle engine, compiled with hg-engine's own headers. hg-engine is built with arm-none-eabi-gcc, whose
# enums are as small as their values: -enum min gives the same struct layouts.
libhgengine_c_args = [
    '-thumb',
    '-enum', 'min',
    '-D__attribute__(x)=',
]

libhgengine_srcs = files(
{srcs},
    'pokeplatinum/support.c',
    'entry_points.c',
)

libhgengine = static_library('hgengine',
    sources: libhgengine_srcs,
    c_args: libhgengine_c_args,
    link_args: ['-library', '-main', '""', '-nostdlib'],
    include_directories: include_directories('include'),
    pic: false
)
''')
    n = write_entry_points(commit)
    print(f'lib/hg_engine: {len(CORE)} sources, {len(hdrs)} headers, {n} entry points from hg-engine {commit}')


main()
