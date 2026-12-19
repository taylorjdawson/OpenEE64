"""data_mod: a mod's data made from a second install of the game: that game's db tables as changes to Empire Earth's,
in syntax B as the game's own reader takes it (src/Empire Earth/Mods/EEModScript.cpp), and the proof that the changes
give that game's tables.

  python -I tools/data_mod.py make OUT [--data DIR | --game DIR --base DIR [--aoc-data-order]]
        --aoc-data-order: build from the two installs with Art of Conquest's archive before Empire Earth's loose
        files. A merged tree has already discarded shadowed files, so cannot supply this option. Loose patch
        database tables remain excluded in either order (open_data.INSTALL_SKIP).
        First the mod's files besides its script (make_files): OUT/Data/Db's tables no kind is for (dbcivpowers,
        which the mod's native module reads), OUT/Strings/<language>.txt (its strings by key, tools/lang_strings.py
        --keyed) and OUT/Data's files of Art of Conquest that are not Empire Earth's (models, textures, sounds, maps,
        campaigns: hard links of the install's files). Then OUT/data.lua: Art of Conquest as a mod (MOD below), made
        from the two games' tables and naming strings by the keys of the one exe and of that Strings file, beside
        the mod.ini of its native module's folder (an OUT that has a mod.ini keeps it; this tool writes none of its
        own), and OUT.data.json beside the folder: what was written, and what the reader cannot yet take, cell by
        cell, each with its reason (REASONS), with counts
  python -I tools/data_mod.py check OUT [--data DIR | --game DIR --base DIR] [--negative]
        the proof, offline: OUT/data.lua read as the game's reader reads it (with OUT/Strings/0409.txt's keys) and
        applied to Empire Earth's tables gives Art of Conquest's tables row by row and field by field, but for the
        cells OUT.data.json lists, and each of those is a real difference; and every refusal of the reader's EEModScript.cpp is one of the model's
        (reader_problems). --negative: the file is also broken in memory in nine ways, and each must be caught.

The tables are read as the game reads them: from the installs through the game's data path (tools/eemodel/sources.py:
--game, else $EE_GAME_DIR, else the Art of Conquest install; --base, else $EE_BASE_GAME_DIR, else the original game's
install), or with --data DIR from the binary trees tools/open_data.py builds from them (DIR/tree-ee-binary/Data/Db
and DIR/tree-binary/Data/Db). The build runs make and check (build_step) for Empire Earth's exe, the one exe a mod is
for, when the Art of Conquest install (or $EE_OPEN_DATA's trees) is there: the mod goes to <out>/mods/Art of
Conquest, beside the mod's native module (tools/build.py builds it there first, with the mod's own mod.ini, which
make then keeps; without the module, as with a sanitizer, make copies that mod.ini in), off in the load order until
its player turns it on, as every mod, and is kept while what it is made from is the same (inputs_hash); without the
install what an earlier build made there is taken out. The epochs' titles of Art of Conquest come from its install's
Language.dll, and with the trees from the repository's Language.rc (the report says which).
Nothing made from the installs is kept in the repository.

How a table is changed. The model below is the game's reader: ModTable is EEModTable (src/Empire Earth/Mods/
EEModTable.cpp), ModScript the blocks, epochs and roles of EEModScript.cpp, rule for rule, so the proof applies the
file as the game would.
  - A row is compared with the other game's row at the same place (the tech tree: the same slot of the same epoch),
    by the fields of Empire Earth's layout (the one the exe reads), as the game sees them: a text up to its end, a
    tech's prerequisites as one list, whether a tech has an epoch, a unit's roles. A row empty in both games counts
    as equal (the two games' files fill an empty row differently).
  - A row that differs gets a block on its name (its own text, else "#<place>"): kind "Name" { field = value }.
    A tech's epoch and obsolete epoch, and a unit's epoch, are epochs (ee.epochs.bronze); nil (none, never) is an
    assignment, technology "Name".obsolete = nil, as a block cannot hold a nil (the reader keeps never the number
    past the last epoch's as a new epoch is added, EEModMoveNever; a unit's epoch counts from 1, none is 0). An
    epoch's own prerequisites are its record's (the reader writes them there). A row's own name (its label or
    name) is an assignment too, the last statement on the row: kind "Old".label = "New" (a block refuses it).
  - A row the other game empties is taken out, kind "Name":remove(), where the table's empty row is a record; else
    its fields are made the other game's empty row's, its name "" among them.
  - The rows past the table's end (the epoch's last slot) are made in their order, each a copy of the row it differs
    from least: kind "Name" { based_on = "Other", ... }; a tech of another epoch than its copy's says epoch = ...;
    a new epoch is ee.epochs.add(name, title, { after = the epoch before it }). A row whose name is no name the
    reader makes a row by (another row's, "", one that starts with #) is made by the name "<the mod's id> <place>"
    and given its own after; an empty row of a table whose empty row is a record is made by that name and taken
    out, which leaves the record at its place.
  - A value is a number, true / false or a text: the reader takes no row's name in a number field, so a reference
    to a row is its number (a tech's prerequisites are by name where the name finds the tech). A string's id (a
    field of one value that holds one, EEModHoldsStringID) is compared and written as the string's key, as the
    reader reads and writes it: the one exe's key, or one of the mod's Strings file (OUT/Strings/0409.txt, read as
    the reader reads it), which the reader gives a new id; a number where the one exe has a string is refused.
What the reader cannot take is not written: each cell of it is listed with its reason, and the proof wants exactly
those cells to differ. Where a new row could not be made, the rows after it are compared by name with the rows they
stand for, and only the shift of their place is excused. Fields of Art of Conquest's layout that Empire Earth's has
no place for, the table no kind is for (dbcivpowers, a mod's native module's), and the tables outside the layouts are
listed apart; so are the rows the file names by place ("#<place>"). check also has the file compiled by Lua 5.4
itself (the vendored src/ThirdParty/lua, its luac built under build/tools once).
"""
import argparse
import collections
import json
import os
import pathlib
import re
import shutil
import stat
import struct
import sys
import time

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE / 'eedata'))
sys.path.insert(0, str(HERE / 'eemodel'))
import binfmt       # noqa: E402  (tools/eedata: the db files' containers and records)
import ee           # noqa: E402  (AOC_MOD_SRC: the folder of the mod's native module)
import mod_kinds    # noqa: E402  (the kinds of EEModScript.cpp, EEModTable::MakeFieldName)

ROOT = HERE.parent
SPECS = {'ee': HERE / 'eedata' / 'specs.json', 'aoc': HERE / 'eedata' / 'specs.aoc.json'}
TREES = {'ee': 'tree-ee-binary', 'aoc': 'tree-binary'}
STRING_IDS = ROOT / 'include' / 'ee' / 'EEStringIDs.h'
TECH_IDS = ROOT / 'include' / 'ee' / 'EETechTreeTechID.h'
LUA_SOURCE = ROOT / 'src' / 'ThirdParty' / 'lua' / 'src'
LUAC_DIR = ROOT / 'build' / 'tools' / 'luac'

# The mod the build makes: its folder (under <out>/mods) and the mod.ini of its native module's folder, the mod's one
# description (mod_value: its Id, the one other mods ask for, mods/NeoEE: ee.mods.active("unearthed.aoc"), and its
# Name). This tool writes no mod.ini of its own.
MOD = {'folder': 'Art of Conquest', 'ini': ee.AOC_MOD_SRC / 'mod.ini'}
# the mod's own data files, which Art of Conquest's data lacks (its main menu's title picture): copied into its Data
# folder after the install's (make_files), as src/Empire Earth/Data's go into the game's
OWN_DATA = ROOT / 'src' / 'Art of Conquest' / 'Data'

TT = 'dbtechtree'
# Art of Conquest's epochs (its kOriginalEpochCount), for once the two-game switch is stripped and the source holds
# Empire Earth's alone
AOC_EPOCH_COUNT = 15
EFFECTS = 'dbeffects'
# The fields of Art of Conquest's unit record that Empire Earth's has not, written as the units' own numbers: (the
# record's field, the own number's name) (ee/EEUnitClassRecord.h's accessors)
RECORD_NUMBERS = [('mCanMoveInSpace', 'can_move_in_space'), ('mPackedType', 'packed_type'),
                  ('mRemainsType', 'remains_type'), ('mHasSpecialAttack', 'has_special_attack')]
# The numbers Art of Conquest's code has where Empire Earth's has others or none, which no table of it holds: (unit
# type, the units' own number's field, the value, the function of Art of Conquest's code). include/ee/EEUnitClassIDs.h
CODE_NUMBERS = [
    (0x42, 'goal_queues', 5, 'EEUnitClass::GetNumGoalQueues: the airport'),          # kUnitTypeAirport
    (0x41, 'goal_queues', 3, 'EEUnitClass::GetNumGoalQueues: the navy yard'),        # kUnitTypeNavyYard
    (0x33a, 'work_radius', 2.0, 'EEIsInWorkReach: the robotic farm'),                # kUnitTypeRoboticFarm
]
# The same of its technologies: (technology id, the technologies' own number's field, the value, the function)
TECH_CODE_NUMBERS = [
    (15020, 'computer_first_goal', 1, 'EECPCivilizationManager::Update: the Future Research Sentinel'),
]
OBJECTS = 'dbobjects'
PREMADE = 'dbpremadecivs'
CATEGORIES = 'dbcivilization'
# The civilization categories the mod's native module adds after its table's, by name (EEAoCRegisterPowersCategory)
MODULE_CATEGORIES = ['Special Powers']


def string_id(name):
    """The game's string id of that name (include/ee/EEStringIDs.h)"""
    return int(re.search(r'#define\s+' + name + r'\s+(\d+)', STRING_IDS.read_text(encoding='latin-1')).group(1))


# The string ids the game names a category's level with: a bonus up to level 0x25, a power past it (EEModLevelNameID)
CIV_BONUS_BASE = string_id('IDS_CIV_BONUS_BASE')
CIV_POWER_BASE = string_id('IDS_CIV_POWER_BASE')
# While a mod adds a category, every category has 60 levels, those past its table's record 0 (EECivilizationManager::
# Load: mLevelCount)
CIV_LEVELS = 60
# A premade civilization's file name holds fewer letters (EECivilizationEntry::mFileName)
PREMADE_NAME = 100
PREREQUISITE_FIELDS = ('mPrerequisite1', 'mPrerequisite2', 'mPrerequisite3', 'mPrerequisite4')
EPOCH_FIELDS = ('mEpoch', 'mAvailableWithEpoch', 'mResearchedWithEpoch')
# the numbers an epoch's own row keeps, which a script never writes (EEModSetNamed)
EPOCH_NUMBERS = ('mID', 'mNextEpoch', 'mEpoch', 'mObsoleteEpoch', 'mFirstNodeID')
NO_UNIT_TYPE = (-1, 0xffffffff)
# Fields only Art of Conquest's layout has that the comparison takes in another form
READ_AS = {
    'dbtechtree.mResearchedWithEpoch': "compared as whether the tech has an epoch (Art of Conquest's "
                                       "EETechTreeNode::Load: none when it is off and the tech names no "
                                       "prerequisite), which a script gives as technology \"Name\".epoch = nil",
    'dbtechtree.mAvailableWithEpoch': "not read (Art of Conquest's EETechTreeNode::Load does not ask it: it is off "
                                      "for the same techs, available_with_epoch_unlike_researched_with_epoch below)",
}

# Why a cell is not written: the reader has no form for it (yet)
REASONS = {
    'epoch_name': "an epoch's own row's label changed so that its internal name (EEEpochNameFromLabel) would change: "
                  "an epoch's internal name is what ee.epochs finds it by, and never changes",
    'unmade': "a new epoch that no epoch of the other game's chain comes before (ee.epochs.add places a new epoch "
              "after or before another), or a row of such an epoch",
    'off_place': "the row stands off its place, compared by name with the row it stands for: an earlier new row of "
                 "its table (of its epoch) could not be made (a reference to a row by its number then names "
                 "another row)",
    'epoch_number': "a number an epoch's own row keeps (its id, next, own epoch, obsolete epoch, first node id): the "
                    "reader keeps them, a script places an epoch with ee.epochs.add / after / before",
    'not_an_epoch': "a unit's or a tech's epoch, or a tech's obsolete epoch, that is no epoch's number (nor never, "
                    "none; a unit's counts from 1)",
    'range': "a value the record holds that the reader refuses for the field's type (a true / false above 1)",
    'not_a_number': "a float that is not a number: no Lua value gives its bits",
    'roles_shared': "the unit's roles go by its unit type, and another unit has that unit type",
    'string_key': "a string's id whose key the reader does not find: neither the one exe's string nor one of the "
                  "mod's Strings file",
    'string_number': "a number in a field that holds a string's id where Art of Conquest has no string of that id and "
                     "the one exe has one: the reader takes a string there by its key only",
    'string_run': "a control's string_table_begin or string_table_end, the end of a run of strings by their places, "
                  "that is a mod's new string, which has no place among the game's (EEModCheckStringRun)",
}


def fail(text):
    sys.exit('data_mod: ' + text)


# ---------------------------------------------------------------- the tables, as the game finds them

def data_dir(arg=None):
    """The folder of the binary trees (tools/open_data.py) -> None when there is none"""
    for d in (arg, os.environ.get('EE_OPEN_DATA'), ROOT / 'build' / 'open_data'):
        if d and all((pathlib.Path(d) / t / 'Data' / 'Db' / 'dbobjects.dat').is_file() for t in TREES.values()):
            return pathlib.Path(d)
    return None


def install_sources(game=None, base=None):
    """The data paths of the two installs (tools/eemodel/sources.py) -> None when one of them is not there"""
    import sources
    dirs = sources.game_dirs(game, base)
    if len(dirs) < 2:
        return None
    b = dirs[1]
    return {'ee': sources.sources(b, b), 'aoc': sources.sources(game, base)}


def read_tables(a):
    """{game: {stem: bytes}} of every db file of both games, and what they were read from"""
    out = {'ee': {}, 'aoc': {}}
    paths = None if a.data else install_sources(a.game, a.base)
    if paths is None:
        d = data_dir(a.data)
        if d is None:
            fail('no Art of Conquest install and Empire Earth install (--game, --base, $EE_GAME_DIR, '
                 '$EE_BASE_GAME_DIR) and no binary trees (--data, $EE_OPEN_DATA, build/open_data)' if not a.data else
                 '%s holds no %s' % (a.data, ' and '.join(TREES.values())))
        for g, tree in TREES.items():
            for p in sorted((d / tree / 'Data' / 'Db').glob('*.dat')):
                out[g][p.stem.lower()] = p.read_bytes()
        out['civilizations'] = {p.name.lower(): p.read_bytes()
                                for p in sorted((d / TREES['aoc'] / 'Data' / 'Civilizations').glob('*.civ'))}
        return out, 'the binary trees in %s' % d
    import sources
    for g, path in paths.items():
        names = sorted({n for s in path for n in s.names('db\\') if n.endswith('.dat')})
        for n in names:
            stem = n[len('db\\'):-len('.dat')]
            if '\\' not in stem:
                out[g][stem] = sources.resolve(path, n).read(n)
    # (Art of Conquest's premade civilizations' files: the ones Empire Earth has not are declared, by their upgrades)
    out['civilizations'] = {}
    for n in sorted({n for s in paths['aoc'] for n in s.names('civilizations\\') if n.endswith('.civ')}):
        out['civilizations'][n[len('civilizations\\'):].lower()] = sources.resolve(paths['aoc'], n).read(n)
    # (the Art of Conquest install's strings: its epochs' titles, of an English install; a translation's are not taken,
    # so that the mod's tables are the same whatever the install's language: the players of a game share them)
    language = sources.game_dirs(a.game, a.base)[0] / 'Language.dll'
    if language.is_file() and a.language in (None, ENGLISH):
        out['language'] = language.read_bytes()
    return out, 'the installs (%s)' % ', '.join(s.label for s in paths['aoc'])


def dll_strings(data):
    """The RT_STRING entries of a PE file's resources (a retail Language.dll) -> {id: text}; the first language of
    each block"""
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    if data[pe:pe + 4] != b'PE\0\0':
        fail('Language.dll is no PE file')
    sections, optional_size = struct.unpack_from('<H', data, pe + 6)[0], struct.unpack_from('<H', data, pe + 20)[0]
    optional = pe + 24
    directories = optional + (96 if struct.unpack_from('<H', data, optional)[0] == 0x10b else 112)
    rsrc = struct.unpack_from('<I', data, directories + 8 * 2)[0]
    table = optional + optional_size
    spans = [struct.unpack_from('<IIII', data, table + 40 * k + 8) for k in range(sections)]

    def offset(rva):
        for size, address, raw_size, raw in spans:
            if address <= rva < address + max(size, raw_size):
                return raw + rva - address
        fail('Language.dll: no section holds 0x%x' % rva)
    base = offset(rsrc)

    def entries(at):
        named, ids = struct.unpack_from('<HH', data, base + at + 12)
        return [struct.unpack_from('<II', data, base + at + 16 + 8 * k) for k in range(named + ids)]
    strings = {}
    for kind, at in entries(0):
        if kind != 6 or not at & 0x80000000:
            continue
        for block, at2 in entries(at & 0x7fffffff):
            languages = entries(at2 & 0x7fffffff) if at2 & 0x80000000 else []
            if not languages or languages[0][1] & 0x80000000:
                continue
            rva, size = struct.unpack_from('<II', data, base + languages[0][1])
            q = offset(rva)
            for k in range(16):
                n = struct.unpack_from('<H', data, q)[0]
                if n:
                    strings[((block - 1) << 4) | k] = data[q + 2:q + 2 + 2 * n].decode('utf-16-le')
                q += 2 + 2 * n
    return strings


def load_spec(game):
    return json.loads(SPECS[game].read_text(encoding='utf-8'))


def harmonised(spec, other):
    """The spec with the other game's empty-row values for the tables whose spec has none and whose record is the
    other game's field for field: an empty row is then the same in both games (for the rule "empty in both is
    equal"; the reader's own empty record stays the spec's)"""
    out = json.loads(json.dumps(spec))
    for name, t in out['tables'].items():
        o = other['tables'].get(name)
        if o and not t['hole'] and o['hole'] and \
                out['structs'][t['struct']]['fields'] == other['structs'][o['struct']]['fields']:
            t['hole'] = dict(o['hole'])
    return out


# ---------------------------------------------------------------- EEModTable

def own_numbers():
    """EEModTable.cpp's kModOwnNumbers: {table: [field, ...]}, the numbers a row holds that its record has no place for
    (read from the reader's source, so that the two cannot differ)"""
    text = (ROOT / 'src' / 'Empire Earth' / 'Mods' / 'EEModTable.cpp').read_text(encoding='latin-1')
    body = text[text.index('kModOwnNumbers[kModOwnNumberCount] = {'):]
    body = body[:body.index('};')]
    out = {}
    for table, field in re.findall(r'\{"(\w+)", "(\w+)", (?:true|false)\}', body):
        out.setdefault(table, []).append(field)
    return out


OWN_NUMBERS = own_numbers()


class Row:
    __slots__ = ('rec', 'lead', 'lst', 'head', 'serial', 'has_own_list', 'own_list', 'has_own_mark', 'own_mark',
                 'own_numbers')

    def __init__(self, rec, lead=(), lst=(), head=False):
        self.rec = bytearray(rec)
        self.lead = list(lead)
        self.lst = list(lst)
        self.head = head
        self.serial = 0
        self.has_own_list = False
        self.own_list = []
        self.has_own_mark = False
        self.own_mark = False
        self.own_numbers = {}

    def copy(self):
        r = Row(self.rec, self.lead, self.lst, self.head)
        r.serial, r.has_own_list, r.own_list = self.serial, self.has_own_list, list(self.own_list)
        r.has_own_mark, r.own_mark = self.has_own_mark, self.own_mark
        r.own_numbers = dict(self.own_numbers)
        return r


def lead_spec(text):
    """A lead string spec "Name", "Name[n]" or "A|B[n]" -> (first, second or '', n; 0: one string)"""
    bar, bracket = text.find('|'), text.find('[')
    count = int(text[bracket + 1:text.index(']')]) if bracket >= 0 else 0
    first = text[:bar if bar >= 0 else (bracket if bracket >= 0 else len(text))]
    second = text[bar + 1:bracket] if bar >= 0 else ''
    return first, second, count


class ModTable:
    """EEModTable: a db table's rows by their bytes, in one game's layout (the spec the exe's EEDataTextSpecs.h is
    generated from)"""

    def __init__(self, name, spec, data):
        tspec = spec['tables'][name]
        st = spec['structs'][tspec['struct']]
        self.name = name
        self.container = tspec['container']
        self.size = st['size']
        self.fields = binfmt.exported(st['fields'])
        self.by_name = {f['name'].lower(): f for f in self.fields}
        self.leads = list(tspec.get('lead') or [])
        self.list_name = tspec['list'][0] if tspec.get('list') else None
        self.list_signed = bool(tspec.get('list')) and tspec['list'][1] == 's32'
        self.row_names = {int(k): v.encode('latin-1') for k, v in spec.get('row_names', {}).get(name, {}).items()}
        hole = binfmt.hole_record(tspec, st)
        self.hole = hole if any(hole) else None
        t = binfmt.parse(name, data, spec)
        self.rows = []
        if t.epochs is not None:
            for e in t.epochs:
                self.rows.append(Row(e.epoch.rec, e.epoch.lead, [x & 0xffffffff for x in e.epoch.lst], True))
                for r in e.nodes:
                    self.rows.append(Row(r.rec, r.lead, [x & 0xffffffff for x in r.lst]))
        else:
            for r in t.rows:
                self.rows.append(Row(r.rec, r.lead, [x & 0xffffffff for x in r.lst]))
        self.next_serial = 1
        for r in self.rows:
            r.serial = self.next_serial
            self.next_serial += 1
        self.field_names = self.get_field_names()
        self.script_names = [mod_kinds.make_field_name(n) for n in self.field_names]
        self.own_numbers = list(OWN_NUMBERS.get(name, []))
        self.field_names += self.own_numbers
        self.script_names += self.own_numbers
        self.version = 0
        self._index = None

    # ---- names
    def get_field_names(self):
        out = []
        for lead in self.leads:
            first, second, _ = lead_spec(lead)
            out.append(first)
            if second:
                out.append(second)
        out += [f['name'] for f in self.fields]
        if self.list_name:
            out.append(self.list_name)
        return out

    def find_layout_name(self, name):
        for n in self.field_names:
            if n.lower() == name.lower():
                return n
        for n, s in zip(self.field_names, self.script_names):
            if s == name:
                return n
        return ''

    def find_field(self, name):
        return self.by_name.get(name.lower())

    def row_name(self, i):
        for k in ('label', 'mName'):
            f = self.find_field(k)
            if f is None or f['type'] != 'str':
                continue
            text = binfmt.field_value(f, self.rows[i].rec)[0]
            if text:
                return bytes(text)
        if i in self.row_names:
            return self.row_names[i]
        return b'#%d' % i

    def find_row(self, name):
        if name[:1] == b'#':
            m = re.fullmatch(rb'#[ \t\n\v\f\r]*([+-]?[0-9]+)', name)
            if not m:
                return -1
            i = int(m.group(1))
            return i if 0 <= i < len(self.rows) else -1
        if self._index is None or self._index[0] != self.version:
            index = {}
            for i in range(len(self.rows)):
                index.setdefault(self.row_name(i).lower(), i)   # (PlatStrICmp: ASCII)
            self._index = (self.version, index)
        return self._index[1].get(name.lower(), -1)

    def find_row_by_serial(self, serial):
        for i, r in enumerate(self.rows):
            if r.serial == serial:
                return i
        return -1

    # ---- fields
    def find_lead(self, name):
        at = 0
        for lead in self.leads:
            first, second, count = lead_spec(lead)
            stride = 2 if second else 1
            count = count or 1
            if first.lower() == name.lower():
                return at, stride, count
            if second and second.lower() == name.lower():
                return at + 1, stride, count
            at += stride * count
        return None

    def is_list_field(self, name):
        return self.list_name is not None and self.list_name.lower() == name.lower()

    def is_own_number(self, name):
        return name in self.own_numbers

    def field_count(self, i, name):
        if self.is_own_number(name):
            return 1
        if self.is_list_field(name):
            return len(self.rows[i].lst)
        lead = self.find_lead(name)
        if lead:
            return lead[2]
        f = self.find_field(name)
        if f is None:
            return -1
        if f['type'] == 'str':
            return 1
        return f['count'] * 2 if f['type'] == 'pair_f32' else f['count']

    def get(self, i, name, index):
        """-> ('n', number) / ('t', bytes), or raises TableError"""
        r = self.rows[i]
        count = self.field_count(i, name)
        if count < 0:
            raise TableError('no field ' + name)
        if index < 0 or index >= count:
            raise TableError('%s has %d value(s), there is no %d.' % (mod_kinds.make_field_name(name), count,
                                                                     index + 1))
        if self.is_own_number(name):
            return ('n', r.own_numbers.get(name, 0.0))
        if self.is_list_field(name):
            v = r.lst[index]
            return ('n', float(v - (1 << 32) if self.list_signed and v >= 1 << 31 else v))
        lead = self.find_lead(name)
        if lead:
            return ('t', r.lead[lead[0] + lead[1] * index])
        f = self.find_field(name)
        if f['type'] == 'str':
            return ('t', bytes(binfmt.field_value(f, r.rec)[0]))
        return ('n', element_number(f, r.rec, index))

    def set(self, i, name, index, value):
        """-> None, or the reader's message"""
        r = self.rows[i]
        where = mod_kinds.make_field_name(name)
        count = self.field_count(i, name)
        if count < 0:
            return 'no field ' + name
        if index < 0 or index >= count:
            return '%s has %d value(s), there is no %d.' % (where, count, index + 1)
        if self.is_own_number(name):
            if value[0] == 't':
                return where + ' takes a number'
            r.own_numbers[name] = value[1]
            return None
        lead = self.find_lead(name)
        f = None if lead or self.is_list_field(name) else self.find_field(name)
        is_text = bool(lead) or (f is not None and f['type'] == 'str')
        if is_text != (value[0] == 't'):
            return where + (' takes a text' if is_text else ' takes a number')
        if lead:
            r.lead[lead[0] + lead[1] * index] = value[1]
            return None
        if is_text:
            if len(value[1]) >= f['count']:
                return '%s holds at most %d characters' % (where, f['count'] - 1)
            r.rec[f['off']:f['off'] + f['count']] = value[1] + b'\0' * (f['count'] - len(value[1]))
            if f['name'] in ('label', 'mName'):
                self.version += 1
            return None
        number = value[1]
        kind = f['type'] if f is not None else ('s32' if self.list_signed else 'u32')
        low, high = {'s8': (-128, 127), 'u8': (0, 255), 'bool': (0, 1), 's16': (-32768, 32767), 'u16': (0, 65535),
                     's32': (-2 ** 31, 2 ** 31 - 1), 'u32': (0, 2 ** 32 - 1)}.get(kind, (0, 0))
        if kind not in ('f32', 'pair_f32'):
            if number != number or number in (float('inf'), float('-inf')) or number != int(number) \
                    or not low <= number <= high:
                return '%s takes a whole number from %d to %d, not %r' % (where, low, high, number)
        if f is None:
            r.lst[index] = int(number) & 0xffffffff
            return None
        if kind in ('f32', 'pair_f32'):
            struct.pack_into('<f', r.rec, f['off'] + 4 * index, number)
        else:
            n = binfmt.SIZES[kind]
            struct.pack_into('<' + binfmt.INT_FMT[kind], r.rec, f['off'] + n * index, int(number))
        return None

    def set_list(self, i, name, values):
        if not self.is_list_field(name):
            return mod_kinds.make_field_name(name) + ' is not a list that grows'
        old = list(self.rows[i].lst)
        self.rows[i].lst = [0] * len(values)
        for k, v in enumerate(values):
            e = self.set(i, name, k, ('n', v))
            if e:
                self.rows[i].lst = old
                return e
        return None

    def set_own_list(self, i, values):
        self.rows[i].own_list = list(values)
        self.rows[i].has_own_list = True

    def set_own_mark(self, i, mark):
        self.rows[i].own_mark = mark
        self.rows[i].has_own_mark = True

    # ---- rows
    def add_row(self, source, before=-1):
        r = self.rows[source].copy()
        r.head = False
        r.serial = self.next_serial
        self.next_serial += 1
        at = before
        if at < 0:
            at = len(self.rows)
            if self.container == 'techtree':
                at = source + 1
                while at < len(self.rows) and not self.rows[at].head:
                    at += 1
        self.rows.insert(at, r)
        self.version += 1
        return at

    def add_group(self, source_head):
        r = self.rows[source_head].copy()
        r.head = True
        r.serial = self.next_serial
        self.next_serial += 1
        r.has_own_list, r.own_list, r.has_own_mark = False, [], False
        self.rows.append(r)
        self.version += 1
        return len(self.rows) - 1

    def count_groups(self):
        return sum(1 for r in self.rows if r.head)

    def free_technology_id(self, head):
        """The id a new technology of the group head takes, which no row has: the next after the group's last (its
        epoch's first node id for an empty group); EEModTable::FindFreeTechnologyID"""
        number = int(self.get(head, 'mFirstNodeID', 0)[1])
        taken, at = set(), 0
        for i, r in enumerate(self.rows):
            if r.head:
                at = i
                continue
            n = int(self.get(i, 'mID', 0)[1])
            taken.add(n)
            if at == head and n >= number:
                number = n + 1
        while number in taken:
            number += 1
        return number

    def find_group_head(self, i):
        while i > 0 and not self.rows[i].head:
            i -= 1
        return i

    def move_to_group(self, i, head):
        r = self.rows.pop(i)
        serial = self.rows[head if head < i else head - 1].serial
        at = self.find_row_by_serial(serial) + 1
        while at < len(self.rows) and not self.rows[at].head:
            at += 1
        self.rows.insert(at, r)
        self.version += 1
        return at

    def take_back_row(self, i):
        del self.rows[i]
        self.version += 1

    def remove_row(self, i):
        if self.hole is not None:
            empty = Row(self.hole, [b''] * len(self.rows[i].lead), [], self.rows[i].head)
            empty.serial = self.next_serial
            self.next_serial += 1
            self.rows[i] = empty
        else:
            del self.rows[i]
        self.version += 1


class TableError(Exception):
    pass


def element_number(f, rec, index):
    """One value of a numeric field as the reader's double: the k-th of an array (a pair array flattened)"""
    kind = f['type']
    if kind in ('f32', 'pair_f32'):
        return struct.unpack_from('<f', rec, f['off'] + 4 * index)[0]
    return float(struct.unpack_from('<' + binfmt.INT_FMT[kind], rec, f['off'] + binfmt.SIZES[kind] * index)[0])


def element_raw(f, rec, index):
    """One value of a numeric field as its bits (floats) or integer, for comparing"""
    kind = f['type']
    if kind in ('f32', 'pair_f32'):
        return struct.unpack_from('<I', rec, f['off'] + 4 * index)[0]
    return struct.unpack_from('<' + binfmt.INT_FMT[kind], rec, f['off'] + binfmt.SIZES[kind] * index)[0]


# ---------------------------------------------------------------- Lua values, as a script hands them over

class LuaTable:
    """A table constructor's entries: {key: value} (positional entries at 1, 2, ...; a nil entry is no entry)"""

    def __init__(self, items):
        self.items = items

    def rawlen(self):
        n = 0
        while n + 1 in self.items:
            n += 1
        return n


class EpochRef:
    """ee.epochs.NAME, looked up when the statement runs"""

    def __init__(self, name):
        self.name = name


def lua_type(v):
    if v is None:
        return 'nil'
    if isinstance(v, bool):
        return 'boolean'
    if isinstance(v, (int, float)):
        return 'number'
    if isinstance(v, bytes):
        return 'string'
    if isinstance(v, LuaTable):
        return 'table'
    return 'userdata'


class ScriptError(Exception):
    pass


class Handle:
    """A row as a script holds it (EEModScriptRow): its table and serial"""

    def __init__(self, table, serial):
        self.table, self.serial = table, serial


class Unmade:
    def __init__(self, word, name):
        self.word, self.name = word, name


# ---------------------------------------------------------------- the strings by key (EEModStrings.cpp)

CONTROLS = 'dbuicontrols'
STRING_RUN = ('mStringTableBegin', 'mStringTableEnd')
# the control types whose mStringTableBegin and mStringTableEnd hold the number the control shows (EEModScript.cpp)
NUMBER_CONTROL_TYPES = (5, 6, 0x14, 0x15, 0x18, 0x19)
STRINGS_FILE = pathlib.PurePath('Strings', '0409.txt')
ENGLISH = 0x0409   # (the language of the game's string table and of the mods' first Strings file)


def holds_string_id(t, i, field):
    """EEModHoldsStringID: whether the field (the layout's name) of row i holds a string's id, which a script writes as
    the string's key (EEModTable::HoldsStringID: "String" in its name, or a name that ends with NameID), but a number
    control's string_table_begin and string_table_end"""
    if 'String' not in field and not (len(field) > 6 and field[-6:].lower() == 'nameid'):
        return False
    if t.name.lower() != CONTROLS or field not in STRING_RUN:
        return True
    return int(t.get(i, 'mControlType', 0)[1]) not in NUMBER_CONTROL_TYPES


def strings_file_keys(path):
    """The keys of a mod's Strings file as EEModReadStringsFile reads them (lower case) -> {key: its own number (key
    #number = text), or None} (the keys bytes)"""
    data = pathlib.Path(path).read_bytes()
    if data[:3] == b'\xef\xbb\xbf':
        data = data[3:]
    keys = {}
    for line in data.split(b'\n'):
        if line[-1:] == b'\r':
            line = line[:-1]
        text = line.lstrip(b' \t')
        if not text or text[:1] == b';':
            continue
        equals = text.find(b'=')
        if equals <= 0:
            continue   # (the reader logs it and leaves it)
        key, number = text[:equals].rstrip(b' \t').lower(), None
        if b'#' in key:
            name, _, digits = key.partition(b'#')
            if not digits.isdigit() or not name.rstrip(b' \t') or int(digits) >= 0xffff:
                continue   # (the reader logs it and leaves it)
            key, number = name.rstrip(b' \t'), int(digits)
        keys[key] = number
    return keys


class Strings:
    """The strings as a script names them: the one exe's by their keys (lang_strings.game_keys of Empire Earth's,
    src/Empire Earth/Language/LanguageKeys.cpp), and a mod's new ones, the keys of its Strings file no string has:
    first those its lines give a number (key #number = text), each its number where the game has no string of it
    (EEModSetNumberedText), then the rest given ids up from the one above the game's last, past the numbers taken, in
    the order of the keys (EEModSetText). mod_keys: {key: its number or None}"""

    def __init__(self, game_keys, mod_keys, first_new):
        self.keys = dict(game_keys)                  # id -> key
        self.ids = {k: sid for sid, k in game_keys.items()}
        self.new = set()
        if not isinstance(mod_keys, dict):
            mod_keys = dict.fromkeys(mod_keys)
        for key, number in sorted(mod_keys.items()):
            if number is not None and key not in self.ids and number not in self.keys:
                self.ids[key] = number
                self.keys[number] = key
                self.new.add(number)
        for key in sorted(mod_keys):
            if mod_keys[key] is not None:
                continue
            while first_new in self.keys:
                first_new += 1
            if key not in self.ids:
                self.ids[key] = first_new
                self.keys[first_new] = key
                self.new.add(first_new)
                first_new += 1

    def find(self, key):
        """EEModFindString -> its id, -1 for none"""
        return self.ids.get(key.lower(), -1)

    def key_of(self, sid):
        """EEModGetStringKey -> its key, None for none"""
        return self.keys.get(sid)

    def is_new(self, sid):
        return sid in self.new


# ---------------------------------------------------------------- EEModScript

class ModScript:
    """What a mod's script does to the tables (EEModScript.cpp), on ModTables; roles by the base game's rules"""

    def __init__(self, tables, kinds, role_names, rule, strings):
        self.tables = tables                 # stem -> ModTable
        self.strings = strings               # Strings: the game's strings by key and the mod's new ones
        self.kinds = dict(kinds)             # word -> stem
        self.words = {t: w for w, t in kinds}
        self.role_names = role_names         # kUnitRoleNames
        self.rule = rule                     # (unit type, category) -> the rules' roles (a mask)
        self.epoch_names = {}                # gModDatabase.mEpochNames
        self.epoch_sources = {}
        self.first_epoch = -1
        self.mod_roles = {}                  # unit type -> [set, taken] (EEModSetUnitRole)
        self.role_rows = {}                  # sRoleRows: serial -> unit type
        self.declared = []                   # sDeclared: (file name, [(category, level)], civilization file)

    # ---- helpers
    def table(self, word):
        if word not in self.kinds:
            raise ScriptError('%s: there is no such name (no global, no kind, nothing the script set)' % word)
        return self.tables[self.kinds[word]]

    def title(self, t, i):
        return '%s "%s"' % (self.words.get(t.name, t.name), t.row_name(i).decode('latin-1'))

    def check_row(self, t, serial):
        i = t.find_row_by_serial(serial)
        if i < 0:
            raise ScriptError('%s: this row was removed' % t.name)
        return i

    def field_number(self, t, i, name):
        try:
            return int(t.get(i, name, 0)[1])
        except TableError as e:
            raise ScriptError('%s: %s' % (self.title(t, i), e))

    def set_field_number(self, t, i, name, value):
        e = t.set(i, name, 0, ('n', float(value)))
        if e:
            raise ScriptError('%s: %s' % (self.title(t, i), e))

    @staticmethod
    def to_value(v, title, name):
        if isinstance(v, bool):
            return ('n', 1.0 if v else 0.0)
        if isinstance(v, (int, float)):
            return ('n', float(v))
        if isinstance(v, bytes):
            return ('t', v)
        raise ScriptError('%s: %s is a number, true / false or a text, not a %s' % (title, name, lua_type(v)))

    def is_tech_tree(self, t):
        return t.name == TT

    def is_epoch_row(self, t, i):
        return t.find_group_head(i) == i

    def is_own_value(self, t, i, name):
        if self.is_tech_tree(t):
            if i >= 0 and self.is_epoch_row(t, i):
                return name in ('title', 'next', 'after', 'before', 'remove', 'prerequisites')
            return name in ('prerequisites', 'epoch', 'obsolete')
        return t.name.lower() == OBJECTS and name in ('epoch', 'roles')

    def name_field(self, t):
        if t.rows and t.field_count(0, 'label') == 1:
            return 'label'
        if t.rows and t.field_count(0, 'mName') == 1:
            return 'mName'
        return None

    # ---- epochs
    def epoch_name_of(self, t, head):
        return epoch_name_from_label(t.row_name(head))

    def epoch(self, name):
        t = self.tables[TT]
        for i in range(len(t.rows)):
            if self.is_epoch_row(t, i) and self.epoch_name_of(t, i) == name:
                return Handle(t, t.rows[i].serial)
        raise ScriptError('there is no epoch %s' % name)

    def resolve(self, v):
        """A value with its ee.epochs.NAME looked up"""
        if isinstance(v, EpochRef):
            return self.epoch(v.name)
        if isinstance(v, LuaTable):
            return LuaTable({k: self.resolve(x) for k, x in v.items.items()})
        return v

    def test_epoch(self, v):
        if isinstance(v, Handle) and self.is_tech_tree(v.table):
            i = self.check_row(v.table, v.serial)
            if self.is_epoch_row(v.table, i):
                return i
        return -1

    def check_field_epoch(self, v, title, name):
        head = self.test_epoch(v)
        if head < 0:
            raise ScriptError('%s: %s: an epoch is given as itself, as ee.epochs.bronze' % (title, name))
        return head

    def epoch_row_of(self, t, number):
        for i in range(len(t.rows)):
            if self.is_epoch_row(t, i) and self.field_number(t, i, 'mID') == number:
                return i
        return -1

    def find_epoch_before(self, t, number):
        for i in range(len(t.rows)):
            if self.is_epoch_row(t, i) and self.field_number(t, i, 'mNextEpoch') == number \
                    and self.field_number(t, i, 'mID') != number:
                return i
        return -1

    def first_epoch_of(self, t):
        return self.first_epoch if self.first_epoch >= 0 else self.field_number(t, 0, 'mID')

    def unlink_epoch(self, t, serial):
        i = t.find_row_by_serial(serial)
        number = self.field_number(t, i, 'mID')
        nxt = self.field_number(t, i, 'mNextEpoch')
        if nxt == number:
            return
        before = self.find_epoch_before(t, number)
        if before >= 0:
            self.set_field_number(t, before, 'mNextEpoch', nxt)
        if self.first_epoch_of(t) == number:
            if self.epoch_row_of(t, nxt) < 0:
                raise ScriptError("the chain's only epoch stays in it")
            self.first_epoch = nxt
        self.set_field_number(t, i, 'mNextEpoch', number)

    def place_epoch(self, own, other, after):
        t = self.tables[TT]
        a, b = own.serial, other.serial
        if a == b:
            raise ScriptError('an epoch is not put after or before itself')
        self.unlink_epoch(t, a)
        i, k = t.find_row_by_serial(a), t.find_row_by_serial(b)
        number, other_number = self.field_number(t, i, 'mID'), self.field_number(t, k, 'mID')
        if after:
            nxt = self.field_number(t, k, 'mNextEpoch')
            self.set_field_number(t, i, 'mNextEpoch', number if nxt == other_number else nxt)
            self.set_field_number(t, k, 'mNextEpoch', number)
        else:
            before = self.find_epoch_before(t, other_number)
            self.set_field_number(t, i, 'mNextEpoch', other_number)
            if before >= 0:
                self.set_field_number(t, before, 'mNextEpoch', number)
            if self.first_epoch_of(t) == other_number:
                self.first_epoch = number

    def epochs_add(self, name, title, options):
        t = self.tables[TT]
        if not name or epoch_name_from_label(name) != name or name[:6].lower() == b'epoch_':
            raise ScriptError("an epoch's internal name is lower-case letters, digits and underscores: \"%s\" is not"
                              % name.decode('latin-1'))
        for i in range(len(t.rows)):
            if self.is_epoch_row(t, i) and self.epoch_name_of(t, i) == name:
                raise ScriptError('there is an epoch %s already' % name.decode('latin-1'))
        place, source, after = -1, -1, True
        if isinstance(options, LuaTable):
            items = options.items
            if items.get(b'after') is not None:
                place = self.check_epoch(items[b'after'])
            elif items.get(b'before') is not None:
                place = self.check_epoch(items[b'before'])
                after = False
            if items.get(b'from') is not None:
                source = self.check_epoch(items[b'from'])
        if source < 0:
            source = place
        if source < 0:
            raise ScriptError('a new epoch is made from another: { after = epoch }, { before = epoch } or '
                              '{ from = epoch }')
        number = t.count_groups()
        self.move_never(t, number)
        place_serial = t.rows[place].serial if place >= 0 else 0
        source_number = self.field_number(t, source, 'mID')
        i = t.add_group(source)
        t.set(i, 'label', 0, ('t', name))
        for field, value in (('mID', number), ('mEpoch', number), ('mNextEpoch', number),
                             ('mFirstNodeID', (number + 1) * 1000), ('mResearchedEvent', -1), ('mObsoleteEvent', -1)):
            self.set_field_number(t, i, field, value)
        self.epoch_names[number] = title
        self.epoch_sources[number] = source_number
        if place >= 0:
            self.place_epoch(Handle(t, t.rows[i].serial), Handle(t, place_serial), after)

    def move_never(self, t, never):
        """EEModMoveNever: what held the number a new epoch takes as never holds the next one (a unit's epoch counts
        from 1, none is 0: not among them)"""
        for i in range(len(t.rows)):
            if not self.is_epoch_row(t, i) and self.field_number(t, i, 'mID') == 0:
                continue   # (an empty row is no tech)
            if self.field_number(t, i, 'mObsoleteEpoch') == never:
                self.set_field_number(t, i, 'mObsoleteEpoch', never + 1)
            if self.is_epoch_row(t, i) and self.field_number(t, i, 'mNextEpoch') == never:
                self.set_field_number(t, i, 'mNextEpoch', never + 1)

    def check_epoch(self, v):
        head = self.test_epoch(v)
        if head < 0:
            raise ScriptError('an epoch is given as itself, as ee.epochs.bronze')
        return head

    def epoch_has_no_epoch(self, t, i):
        """A tech's epoch, as EEModPushEpoch reads it: True when it has none"""
        r = t.rows[i]
        if r.has_own_mark:
            return r.own_mark
        if t.field_count(i, EPOCH_FIELDS[2]) == 1:
            none = t.get(i, EPOCH_FIELDS[2], 0)[1] == 0
            if r.has_own_list:
                return none and not r.own_list
            return none and all(t.get(i, f, 0)[1] == 0 for f in PREREQUISITE_FIELDS)
        return False

    # ---- a unit's roles
    def roles_of(self, unit_type, category):
        roles = self.rule(unit_type, category)
        s = self.mod_roles.get(unit_type)
        if s is not None:
            roles = (roles | s[0]) & ~s[1]
        return roles

    def set_roles(self, t, i, v, title):
        if not isinstance(v, LuaTable):
            raise ScriptError('%s: roles is a list of role names, { "farm", ... }' % title)
        if v.rawlen() != len(v.items):
            raise ScriptError('%s: roles is a list given whole: { "farm", ... }' % title)
        roles = 0
        for k in range(1, v.rawlen() + 1):
            x = v.items[k]
            if not isinstance(x, bytes):
                raise ScriptError('%s: roles is a list of role names, not of a %s' % (title, lua_type(x)))
            name = x.decode('latin-1')
            if name not in self.role_names:
                raise ScriptError('%s: there is no role "%s"' % (title, name))
            roles |= 1 << self.role_names.index(name)
        unit_type = self.field_number(t, i, 'mUnitType')
        if unit_type < 0:
            raise ScriptError('%s: it has no unit type, and its roles go by its unit type' % title)
        for k in range(len(t.rows)):
            if k != i and self.field_number(t, k, 'mUnitType') == unit_type \
                    and self.roles_of(unit_type, self.field_number(t, k, 'mCategory')) != roles:
                raise ScriptError('%s: its unit type is also %s\'s, which has other roles, and they go by the unit '
                                  'type: give it a unit type of its own' % (title, self.title(t, k)))
        s = self.mod_roles.setdefault(unit_type, [0, 0])
        for k in range(len(self.role_names)):
            bit = 1 << k
            if roles & bit:
                s[0] |= bit
                s[1] &= ~bit
            else:
                s[1] |= bit
                s[0] &= ~bit
        self.role_rows[t.rows[i].serial] = unit_type

    def check_unit_type_write(self, t, i, v, title):
        if isinstance(v, bytes):
            return   # (the field refuses a text itself)
        number = float(self.to_value(v, title, 'mUnitType')[1])
        if number == self.field_number(t, i, 'mUnitType'):
            return
        if t.rows[i].serial in self.role_rows:
            raise ScriptError('%s: its roles were set, and they go by its unit type: give it its unit type before its '
                              'roles' % title)
        if number in self.role_rows.values():
            raise ScriptError('%s: its unit type would be one whose roles a script set on another unit, and they go '
                              'by its unit type: give it a unit type of its own' % title)

    # ---- a field set (EEModSetNamed)
    def set_prerequisites(self, t, i, v, title):
        if not isinstance(v, LuaTable):
            raise ScriptError('%s: prerequisites is a list, { 3080, "Bronze" }' % title)
        values = []
        for k in range(1, v.rawlen() + 1):
            x = v.items[k]
            if isinstance(x, bytes):
                other = t.find_row(x)
                if other < 0:
                    raise ScriptError('%s: there is no technology "%s" to be a prerequisite' % (title,
                                                                                               x.decode('latin-1')))
                values.append(int(t.get(other, 'mID', 0)[1]))
            elif isinstance(x, int) and not isinstance(x, bool) and x != 0:
                values.append(x)
            else:
                raise ScriptError("%s: a prerequisite is a technology's id or its name" % title)
        # (an epoch's own row: its record's fields, which the game reads, never a list)
        epoch = self.is_epoch_row(t, i)
        # (a tech's list holds techs: the game takes an epoch there for the tech's own epoch, never met)
        for x in values if not epoch else []:
            if self.epoch_row_of(t, x) >= 0:
                raise ScriptError('%s: %d is an epoch, which is no prerequisite: a tech is available from its own '
                                  'epoch on (epoch = ee.epochs.bronze)' % (title, x))
        if epoch and len(values) > len(PREREQUISITE_FIELDS):
            raise ScriptError('%s: an epoch has %d prerequisites at most' % (title, len(PREREQUISITE_FIELDS)))
        for k, f in enumerate(PREREQUISITE_FIELDS):
            e = t.set(i, f, 0, ('n', float(values[k]) if epoch and k < len(values) else 0.0))
            if e:
                raise ScriptError('%s: %s' % (title, e))
        if not epoch:
            t.set_own_list(i, values)

    def set_epoch(self, t, i, v, title):
        if v is None:
            t.set_own_mark(i, True)
            return
        head = self.check_field_epoch(v, title, 'epoch')
        at = i
        if t.find_group_head(i) != head:
            at = t.move_to_group(i, head)
        t.set_own_mark(at, False)

    def set_values(self, t, i, field, name, v, title):
        count = t.field_count(i, field)
        entries = len(v.items)
        if t.is_list_field(field):
            length = v.rawlen()
            if length != entries:
                raise ScriptError('%s: %s is a list given whole: { first, second, ... }' % (title, name))
            values = []
            for k in range(1, length + 1):
                x = v.items[k]
                if isinstance(x, bool) or not isinstance(x, (int, float)):
                    raise ScriptError('%s: %s is a list of numbers, not of a %s' % (title, name, lua_type(x)))
                values.append(float(x))
            e = t.set_list(i, field, values)
            if e:
                raise ScriptError('%s: %s' % (title, e))
            return
        if count == 1:
            raise ScriptError('%s: %s is one value, not a list' % (title, name))
        places, values = [], []
        for k in range(1, count + 1):
            if v.items.get(k) is not None:
                places.append(k - 1)
                values.append(self.to_value(v.items[k], title, name))
        if len(places) != entries:
            raise ScriptError('%s: %s holds %d values: a list of them has entries at the places 1 to %d'
                              % (title, name, count, count))
        old = [t.get(i, field, p) for p in places]
        for k, p in enumerate(places):
            e = t.set(i, field, p, values[k])
            if e:
                for j in range(k):
                    t.set(i, field, places[j], old[j])
                raise ScriptError('%s: %s' % (title, e))

    def set_named(self, t, i, name, v, title):
        layout = t.find_layout_name(name)
        field = name
        if layout and not self.is_own_value(t, i, name):
            field = layout
        if self.is_tech_tree(t):
            if field == 'prerequisites':
                return self.set_prerequisites(t, i, v, title)
            if field in PREREQUISITE_FIELDS:
                raise ScriptError("%s: a tech's prerequisites are one list: write prerequisites = { ... }" % title)
            if self.is_epoch_row(t, i):
                if field == 'title':
                    if isinstance(v, bool) or not isinstance(v, (bytes, int, float)):
                        raise ScriptError("%s: an epoch's title is a text" % title)
                    self.epoch_names[self.field_number(t, i, 'mID')] = v if isinstance(v, bytes) else \
                        str(v).encode('latin-1')
                    return None
                if field in ('mID', 'mNextEpoch', 'mObsoleteEpoch', 'mFirstNodeID', 'next') \
                        or field.lower() == 'mepoch':
                    raise ScriptError("%s: an epoch's place is set with epoch:after(other), epoch:before(other) or "
                                      "epoch:remove()" % title)
            else:
                if field == 'epoch':
                    return self.set_epoch(t, i, v, title)
                # (a tech is found by its id: two of one id would be one tech to the game)
                if field == 'mID' and isinstance(v, int) and not isinstance(v, bool) and v != 0:
                    for k in range(len(t.rows)):
                        if k != i and not self.is_epoch_row(t, k) and self.field_number(t, k, 'mID') == v:
                            raise ScriptError("%s: id %d is %s's: a technology's id is its own" % (title, v,
                                                                                                  self.title(t, k)))
                if field.lower() in [f.lower() for f in EPOCH_FIELDS]:
                    raise ScriptError("%s: a tech's epoch is one value: write epoch = an epoch, or nil for none"
                                      % title)
                if field in ('obsolete', 'mObsoleteEpoch'):
                    if field[0] == 'm':
                        raise ScriptError('%s: the epoch a tech is obsolete from is an epoch: write obsolete = an '
                                          'epoch, or nil for never' % title)
                    value = t.count_groups()
                    if v is not None:
                        value = self.field_number(t, self.check_field_epoch(v, title, 'obsolete'), 'mID')
                    self.set_field_number(t, i, 'mObsoleteEpoch', value)
                    return None
        elif t.name.lower() == OBJECTS:
            if field == 'epoch':
                # (the record counts from 1: an epoch's id plus one; nil: none, 0)
                value = 0
                if v is not None:
                    value = self.field_number(self.tables[TT], self.check_field_epoch(v, title, 'epoch'), 'mID') + 1
                self.set_field_number(t, i, 'mEpoch', value)
                return None
            if field == 'mEpoch':
                raise ScriptError("%s: a unit's epoch is an epoch: write epoch = an epoch, or nil for none" % title)
            if field == 'roles':
                return self.set_roles(t, i, v, title)
            if field == 'mUnitType':
                self.check_unit_type_write(t, i, v, title)
        count = t.field_count(i, field)
        if count < 0:
            raise ScriptError('%s has no field %s' % (title, name))
        if isinstance(v, LuaTable):
            return self.set_values(t, i, field, name, v, title)
        if count != 1:
            raise ScriptError('%s: %s holds %d values: write them as a list, %s = { ... }, or one, %s[1] = ...'
                              % (title, name, count, name, name))
        value = self.to_value(v, title, name)
        if holds_string_id(t, i, field):
            # a string's id, written as its key (0 and below: no string, written as the number)
            if value[0] == 't':
                sid = self.strings.find(value[1])
                if sid < 0:
                    raise ScriptError('%s: %s: there is no string "%s" (a mod\'s new string is given in its Strings '
                                      'file or with ee.text)' % (title, name, value[1].decode('latin-1')))
                value = ('n', float(sid))
            elif value[1] > 0 and self.strings.key_of(int(value[1])) is not None:
                raise ScriptError('%s: %s holds a string: write its key, "%s", not its id'
                                  % (title, name, self.strings.key_of(int(value[1])).decode('latin-1')))
            if t.name.lower() == CONTROLS and field in STRING_RUN:
                self.check_string_run(t, i, field, name, int(value[1]), title)
        e = t.set(i, field, 0, value)
        if e:
            raise ScriptError('%s: %s' % (title, e))
        return None

    def check_string_run(self, t, i, field, name, sid, title):
        """EEModCheckStringRun: a run of strings (an end above 0 that is not the begin) goes by the strings' places,
        so its ends are the game's strings and the end is not before the begin"""
        begin, end = (int(t.get(i, f, 0)[1]) for f in STRING_RUN)
        is_begin = field == STRING_RUN[0]
        if (end <= 0 or end == begin) if is_begin else (sid <= 0 or sid == begin):
            return   # (no run)
        if self.strings.is_new(sid) or (not is_begin and self.strings.is_new(begin)):
            raise ScriptError("%s: %s: the control's strings string_table_begin .. string_table_end go by their places "
                              "among the game's, and a mod's new string has none: a run's ends are the game's strings"
                              % (title, name))
        if not is_begin and sid < begin:
            raise ScriptError("%s: %s: the control's strings string_table_begin .. string_table_end end before they "
                              "begin" % (title, name))

    # ---- a block (EEModReadBlock, EEModApplyBlock)
    def read_block(self, block, t, i, title):
        based_on = False
        names = []
        for k in block.items:
            if not isinstance(k, bytes):
                raise ScriptError("%s: a block's entries are name = value" % title)
            if k == b'based_on':
                based_on = True
            elif k in (b'stats_of', b'costs_of'):
                key = b'stats_of' if t.name == 'dbobjects' else b'costs_of' if self.is_tech_tree(t) else None
                if k != key:
                    raise ScriptError("%s: %s is a %s's" % (title, k.decode('latin-1'),
                                                             'unit' if k == b'stats_of' else 'technology'))
            else:
                names.append(k)
        names.sort()
        names = [n.decode('latin-1') for n in names]
        if 'roles' in names and self.is_own_value(t, i, 'roles'):
            names.remove('roles')
            names.append('roles')
        name_field = self.name_field(t)
        fields = []
        for k, n in enumerate(names):
            field = n
            if not self.is_own_value(t, i, n):
                field = t.find_layout_name(n)
                if not field:
                    raise ScriptError('%s: no field %s' % (title, n))
                if name_field is not None and field.lower() == name_field.lower():
                    raise ScriptError("%s: a block does not set %s, the thing's own name (the name the block is on)"
                                      % (title, n))
            for j, other in enumerate(fields):
                if other.lower() == field.lower():
                    raise ScriptError('%s: %s and %s are one field' % (title, names[j], n))
            fields.append(field)
        return based_on, names

    def apply_block(self, t, serial, block, names, title):
        for n in names:
            self.set_named(t, self.check_row(t, serial), n, block.items.get(n.encode('latin-1')), title)

    def row_call(self, h, block):
        t = h.table
        i = self.check_row(t, h.serial)
        title = self.title(t, i)
        if not isinstance(block, LuaTable):
            raise ScriptError('%s: a block is a table of fields, { name = value, ... }' % title)
        based_on, names = self.read_block(block, t, i, title)
        if based_on:
            raise ScriptError('%s is there already: a block that changes it has no based_on' % title)
        self.apply_block(t, h.serial, block, names, title)

    def unmade_call(self, u, block):
        title = '%s "%s"' % (u.word, u.name.decode('latin-1'))
        if not isinstance(block, LuaTable):
            raise ScriptError('%s: a block is a table of fields, { name = value, ... }' % title)
        t = self.table(u.word)
        i = t.find_row(u.name)
        if i >= 0:
            return self.row_call(Handle(t, t.rows[i].serial), block)
        based_on, names = self.read_block(block, t, -1, title)
        if not based_on:
            raise ScriptError('%s: there is no %s of that name (a new one says based_on = "the %s it is a copy of")'
                              % (title, u.word, u.word))
        source = block.items[b'based_on']
        if isinstance(source, bytes):
            src = t.find_row(source)
        elif isinstance(source, Handle):
            if source.table is not t:
                raise ScriptError('a row of %s where one of %s belongs' % (source.table.name, t.name))
            src = self.check_row(t, source.serial)
        else:
            raise ScriptError("%s: based_on is a %s's name" % (title, u.word))
        if src < 0:
            raise ScriptError('%s: based_on = "%s": there is no %s of that name' % (title, source.decode('latin-1'),
                                                                                    u.word))
        name_field = self.name_field(t)
        if name_field is None:
            # (a table whose rows have no name of their own: a new one is named by the place it takes, its end)
            place = b'#%d' % len(t.rows)
            if u.name != place:
                raise ScriptError('%s: a %s has no name of its own: a new one is named by the place it takes, "%s"'
                                  % (title, u.word, place.decode('latin-1')))
            at = t.add_row(src, -1)
        else:
            if not u.name or u.name[:1] == b'#':
                raise ScriptError("%s: a new thing's name is not empty and does not start with # (a place)" % title)
            at = t.add_row(src, -1)
            e = t.set(at, name_field, 0, ('t', u.name))
            if e:
                t.take_back_row(at)
                raise ScriptError('%s: %s' % (title, e))
        is_tech = self.is_tech_tree(t)
        source_id = self.field_number(t, src if src < at else src + 1, 'mID') if is_tech else 0
        serial = t.rows[at].serial
        try:
            self.apply_block(t, serial, block, names, title)
        except ScriptError:
            made = t.find_row_by_serial(serial)
            if made >= 0:
                t.take_back_row(made)
            raise
        # (a new tech the block gave no id of its own takes the next free one of its epoch)
        made = t.find_row_by_serial(serial)
        if is_tech and not self.is_epoch_row(t, made) and self.field_number(t, made, 'mID') == source_id:
            self.set_field_number(t, made, 'mID', t.free_technology_id(t.find_group_head(made)))

    def kind_call(self, word, name):
        t = self.table(word)
        if not isinstance(name, bytes):
            raise ScriptError('a %s is named by its name: %s "Name"' % (word, word))
        i = t.find_row(name)
        if i >= 0:
            return Handle(t, t.rows[i].serial)
        return Unmade(word, name)

    # ---- the statements of a file (Parser)
    def run(self, s):
        op = s[0]
        if op == 'epochs_add':
            _, name, title, options = s
            self.epochs_add(name, title, self.resolve(options))
        elif op == 'block':
            _, target, block = s
            thing = self.epoch(target[1]) if target[0] == 'epoch' else self.kind_call(target[1], target[2])
            block = self.resolve(block)
            if isinstance(thing, Unmade):
                self.unmade_call(thing, block)
            else:
                self.row_call(thing, block)
        elif op == 'add_civilization':
            _, name, options = s
            self.add_civilization(name, self.resolve(options))
        elif op == 'remove':
            _, word, name = s
            thing = self.kind_call(word, name)
            if isinstance(thing, Unmade):
                raise ScriptError('there is no %s "%s"' % (word, name.decode('latin-1')))
            t = thing.table
            t.remove_row(self.check_row(t, thing.serial))
        elif op == 'assign':
            _, target, field, value = s
            thing = self.epoch(target[1]) if target[0] == 'epoch' else self.kind_call(target[1], target[2])
            if isinstance(thing, Unmade):
                raise ScriptError('there is no %s "%s"' % (thing.word, thing.name.decode('latin-1')))
            t = thing.table
            i = self.check_row(t, thing.serial)
            self.set_named(t, i, field, self.resolve(value), self.title(t, i))
        else:
            raise ScriptError('no statement %s' % op)


    # ---- premade civilizations (EEModScript_AddCivilization; Mods/EEModPremadeCivilizations.cpp)
    def string_key_id(self, v, what, field):
        """EEModScriptStringKey"""
        sid = self.strings.find(v) if isinstance(v, bytes) else -1
        if sid < 0:
            raise ScriptError('%s: %s is a string\'s key (the mod\'s Strings file\'s, ee.text\'s or the game\'s), not '
                              '"%s"' % (what, field, v.decode('latin-1') if isinstance(v, bytes) else '?'))
        return sid

    @staticmethod
    def premade_row(t, name):
        """EEModPremadeRow"""
        for i in range(len(t.rows)):
            if t.get(i, 'mFileName', 0)[1].lower() == name.lower():
                return i
        return -1

    def add_civilization(self, name, options):
        what = 'ee.add_civilization("%s")' % name.decode('latin-1')
        if not name or len(name) >= PREMADE_NAME or any(c in b'\\/:*?"<>|' for c in name):
            raise ScriptError("%s: a file's name, of fewer than %u letters" % (what, PREMADE_NAME))
        name_id = era_id = -1
        upgrades, file, has_upgrades = [], None, False
        for key, v in options.items.items():
            field = key.decode('latin-1') if isinstance(key, bytes) else ''
            if field == 'name':
                name_id = self.string_key_id(v, what, 'name')
            elif field == 'era':
                era_id = self.string_key_id(v, what, 'era')
            elif field == 'upgrades':
                has_upgrades = True
                items = v.items if isinstance(v, LuaTable) else {}
                for k in range(1, len(items) + 1):
                    u = items.get(k)
                    if not (isinstance(u, LuaTable) and len(u.items) == 2 and isinstance(u.items.get(1), bytes)
                            and isinstance(u.items.get(2), bytes)):
                        raise ScriptError("%s: upgrades: an upgrade is { a category's name, a level's string key }"
                                          % what)
                    upgrades.append((u.items[1], u.items[2]))
            elif field == 'file':
                if not isinstance(v, bytes) or not v or any(c in b'\\/:' for c in v):
                    raise ScriptError("%s: file is a file's name in the mod's Data\\Civilizations" % what)
                file = v
            elif field == 'computers':
                # (the model keeps no computer player's choice: its epochs are checked)
                items = v.items if isinstance(v, LuaTable) else {}
                self.check_field_epoch(items.get(b'from'), what, 'computers.from')
                self.check_field_epoch(items.get(b'to'), what, 'computers.to')
            else:
                raise ScriptError('%s: a civilization has no "%s" (name, era, upgrades, file, computers)' % (what, field))
        if name_id < 0 or era_id < 0:
            raise ScriptError('%s: a civilization has a name and an era' % what)
        if has_upgrades == (file is not None):
            raise ScriptError('%s: a civilization has upgrades or a file, one of them' % what)
        t = self.tables[PREMADE]
        if self.premade_row(t, name) >= 0:
            return   # (the first declared stands: the game's own, or an earlier mod's)
        source, index = len(t.rows) - 1, 0
        for i in range(len(t.rows)):
            if int(t.get(i, 'mEraNameID', 0)[1]) == era_id:
                source = i
            index = max(index, int(t.get(i, 'mIndex', 0)[1]) + 1)
        at = t.add_row(source, -1)
        for field, value in (('mFileName', ('t', name)), ('mIndex', ('n', index)), ('mNameID', ('n', name_id)),
                             ('mEraNameID', ('n', era_id)), ('mChecksum', ('n', 0))):
            e = t.set(at, field, 0, value)
            if e:
                t.take_back_row(at)
                raise ScriptError('%s: %s' % (what, e))
        self.declared.append((name, upgrades, file))

    def categories(self):
        """The civilization categories in their order (gCivilizationManager.mCategories): (name, its row of the table;
        None for the native module's)"""
        t = self.tables[CATEGORIES]
        out = [(t.get(i, 'label', 0)[1], i) for i in range(len(t.rows)) if int(t.get(i, 'mIndex', 0)[1]) > 0]
        return out + [(n.encode('latin-1'), None) for n in MODULE_CATEGORIES]

    def find_upgrade(self, category, level):
        """EEModFindUpgrade: the upgrade id of a category's level by their names -> None for none (a native module's
        category offers each level)"""
        sid = self.strings.find(level)
        if sid < 0:
            return None
        t = self.tables[CATEGORIES]
        for c, (name, row) in enumerate(self.categories()):
            if name.lower() != category.lower():
                continue
            for i in range(1, CIV_LEVELS + 1):
                if row is not None and (2 * (i - 1) >= t.field_count(row, 'mLevels') or
                                        t.get(row, 'mLevels', 2 * (i - 1))[1] == 0.0):
                    continue
                if (CIV_BONUS_BASE + i if i <= 0x25 else CIV_POWER_BASE + i) == sid:
                    return (c << 6) | i
        return None

    def make_civilizations(self):
        """The declared civilizations' checksums, as the game makes them once the categories loaded
        (EEModMakeDeclaredCivilizations: the upgrades' count, the name's characters and the upgrades' ids; the model
        reads no civilization file, a data file names its upgrades)"""
        t = self.tables[PREMADE]
        for name, upgrades, file in self.declared:
            i = self.premade_row(t, name)
            if file is not None or i < 0:
                continue
            ids = [u for u in (self.find_upgrade(c, l) for c, l in upgrades) if u is not None]
            t.set(i, 'mChecksum', 0, ('n', len(ids) + sum(name) + sum(ids)))


def epoch_name_from_label(label):
    """EEEpochNameFromLabel (src/Empire Earth/Tech Tree/EETechTree.cpp)"""
    if len(label) > 6 and label[:6].lower() == b'epoch ':
        label = label[6:]
    out = bytearray()
    for c in label.lower():
        if 0x61 <= c <= 0x7a or 0x30 <= c <= 0x39:
            out.append(c)
        elif out and out[-1:] != b'_':
            out += b'_'
    while out[-1:] == b'_':
        out = out[:-1]
    return bytes(out)


# ---------------------------------------------------------------- the Lua text: written, and read back

LUA_KEYWORDS = set('and break do else elseif end false for function goto if in local nil not or repeat return then '
                   'true until while'.split())


def lua_string(b):
    out = ['"']
    for c in b:
        if c == 0x5c:
            out.append('\\\\')
        elif c == 0x22:
            out.append('\\"')
        elif 0x20 <= c < 0x7f:
            out.append(chr(c))
        else:
            out.append('\\%03d' % c)
    out.append('"')
    return ''.join(out)


def lua_f32(bits):
    """The Lua number whose double the reader's (float) gives those bits -> None for a NaN"""
    if bits & 0x7f800000 == 0x7f800000:
        if bits & 0x7fffff:
            return None
        return '-math.huge' if bits >> 31 else 'math.huge'
    if bits == 0x80000000:
        return '-0.0'
    x = struct.unpack('<f', struct.pack('<I', bits))[0]
    for p in range(1, 18):
        s = '%.*g' % (p, x)
        if struct.unpack('<I', struct.pack('<f', float(s)))[0] == bits:
            return s
    return repr(x)


def lua_epoch(name):
    text = name.decode('latin-1')
    if re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]*', text) and text not in LUA_KEYWORDS:
        return 'ee.epochs.' + text
    return 'ee.epochs[%s]' % lua_string(name)


class ParseError(Exception):
    pass


TOKEN = re.compile(rb'''
    (?P<space>[ \t\r\n]+) | (?P<comment>--[^\n]*) |
    (?P<number>[0-9]+(?:\.[0-9]*)?(?:[eE][+-]?[0-9]+)?|\.[0-9]+(?:[eE][+-]?[0-9]+)?) |
    (?P<name>[A-Za-z_][A-Za-z0-9_]*) | (?P<string>"(?:[^"\\\n]|\\.)*") | (?P<punct>[{}()\[\]=,.:;-])
''', re.X)


def lua_unescape(body, line):
    out, i = bytearray(), 0
    while i < len(body):
        c = body[i]
        if c != 0x5c:
            out.append(c)
            i += 1
            continue
        e = body[i + 1:i + 2]
        if e.isdigit():
            m = re.match(rb'[0-9]{1,3}', body[i + 1:])
            v = int(m.group(0))
            if v > 255:
                raise ParseError('line %d: decimal escape too large' % line)
            out.append(v)
            i += 1 + len(m.group(0))
            continue
        simple = {b'n': 10, b't': 9, b'\\': 0x5c, b'"': 0x22, b"'": 0x27, b'r': 13, b'a': 7, b'b': 8, b'f': 12,
                  b'v': 11}
        if e not in simple:
            raise ParseError('line %d: an escape the generator does not write: \\%s' % (line, e.decode('latin-1')))
        out.append(simple[e])
        i += 2
    return bytes(out)


class Parser:
    """The statements of a data file, in the forms this tool writes (each a statement of Lua that the game's reader
    runs as the model does): ee.epochs.add(name, title, { after = epoch }); ee.add_civilization(file, { ... });
    epoch { ... }; kind "Name" { ... }; kind "Name":remove(); kind "Name".field = value; epoch.field = value. Anything
    else is refused."""

    def __init__(self, text, kinds):
        self.kinds = set(w for w, _ in kinds)
        self.tokens = []
        line, at = 1, 0
        while at < len(text):
            m = TOKEN.match(text, at)
            if not m:
                raise ParseError('line %d: %r' % (line, text[at:at + 20]))
            kind = m.lastgroup
            if kind not in ('space', 'comment'):
                self.tokens.append((kind, m.group(0), line))
            line += m.group(0).count(b'\n')
            at = m.end()
        self.at = 0

    def peek(self, k=0):
        return self.tokens[self.at + k] if self.at + k < len(self.tokens) else ('end', b'', -1)

    def take(self, kind=None, text=None):
        t = self.peek()
        if (kind and t[0] != kind) or (text is not None and t[1] != text):
            raise ParseError('line %d: %s where %s belongs' % (t[2], t[1].decode('latin-1') or 'the end',
                                                               (text or b'').decode('latin-1') or kind))
        self.at += 1
        return t

    def statements(self):
        out = []
        while self.peek()[0] != 'end':
            out.append(self.statement())
            if self.peek()[1] == b';':
                self.take()
        return out

    def epoch_ref(self):
        self.take('name', b'ee')
        self.take('punct', b'.')
        self.take('name', b'epochs')
        if self.peek()[1] == b'[':
            self.take()
            name = self.string()
            self.take('punct', b']')
            return name
        self.take('punct', b'.')
        return self.take('name')[1]

    def string(self):
        t = self.take('string')
        return lua_unescape(t[1][1:-1], t[2])

    def statement(self):
        t = self.peek()
        if t[1] == b'ee':
            if self.peek(2)[1] == b'add_civilization':
                for x in (b'ee', b'.', b'add_civilization', b'('):
                    self.take(text=x)
                name = self.string()
                self.take('punct', b',')
                options = self.table()
                self.take('punct', b')')
                return ('add_civilization', name, options)
            if self.peek(4)[1] == b'add':
                for x in (b'ee', b'.', b'epochs', b'.', b'add', b'('):
                    self.take(text=x)
                name = self.string()
                self.take('punct', b',')
                title = self.string()
                self.take('punct', b',')
                options = self.table()
                self.take('punct', b')')
                return ('epochs_add', name, title, options)
            target = ('epoch', self.epoch_ref())
        elif t[0] == 'name' and t[1].decode('latin-1') in self.kinds:
            word = self.take('name')[1].decode('latin-1')
            target = ('kind', word, self.string())
        else:
            raise ParseError('line %d: not a statement of a data file: %s' % (t[2], t[1].decode('latin-1')))
        n = self.peek()
        if n[1] == b'{':
            return ('block', target, self.table())
        if n[1] == b':' and target[0] == 'kind':
            self.take()
            self.take('name', b'remove')
            self.take('punct', b'(')
            self.take('punct', b')')
            return ('remove', target[1], target[2])
        if n[1] == b'.':
            self.take()
            field = self.take('name')[1].decode('latin-1')
            self.take('punct', b'=')
            return ('assign', target, field, self.value())
        raise ParseError('line %d: %s after a thing' % (n[2], n[1].decode('latin-1')))

    def table(self):
        self.take('punct', b'{')
        items, position = {}, 0
        while self.peek()[1] != b'}':
            if self.peek()[0] == 'name' and self.peek(1)[1] == b'=':
                key = self.take()[1]
                self.take()
                v = self.value()
            elif self.peek()[1] == b'[':
                self.take()
                key = self.number()
                if not isinstance(key, int):
                    raise ParseError('line %d: a list place is a whole number' % self.peek()[2])
                self.take('punct', b']')
                self.take('punct', b'=')
                v = self.value()
            else:
                position += 1
                key = position
                v = self.value()
            if key in items:
                raise ParseError('line %d: %r given twice' % (self.peek()[2], key))
            if v is not None:
                items[key] = v
            if self.peek()[1] in (b',', b';'):
                self.take()
            elif self.peek()[1] != b'}':
                raise ParseError('line %d: %s in a table' % (self.peek()[2], self.peek()[1].decode('latin-1')))
        self.take('punct', b'}')
        return LuaTable(items)

    def number(self):
        negative = False
        if self.peek()[1] == b'-':
            self.take()
            negative = True
        if self.peek()[1] == b'math':
            self.take()
            self.take('punct', b'.')
            self.take('name', b'huge')
            return float('-inf') if negative else float('inf')
        t = self.take('number')[1].decode('latin-1')
        v = float(t) if any(c in t for c in '.eE') else int(t)
        return -v if negative else v

    def value(self):
        t = self.peek()
        if t[1] in (b'-', b'math') or t[0] == 'number':
            return self.number()
        if t[0] == 'string':
            return self.string()
        if t[1] == b'{':
            return self.table()
        if t[1] in (b'true', b'false'):
            self.take()
            return t[1] == b'true'
        if t[1] == b'nil':
            self.take()
            return None
        if t[1] == b'ee':
            return EpochRef(self.epoch_ref())
        raise ParseError('line %d: %s is not a value of a data file' % (t[2], t[1].decode('latin-1')))


def parse_file(text, kinds):
    try:
        return Parser(text, kinds).statements()
    except ParseError as e:
        raise ScriptError('the file: %s' % e)


# ---------------------------------------------------------------- the two games: what is compared

class Games:
    """Both games' layouts and tables, the base game's ModTables to start from, the kinds, the roles' rules, the
    epochs' titles"""

    def __init__(self, files):
        self.files = files
        self.spec = {'ee': load_spec('ee'), 'aoc': load_spec('aoc')}
        self.empty_spec = {'ee': harmonised(self.spec['ee'], self.spec['aoc']),
                           'aoc': harmonised(self.spec['aoc'], self.spec['ee'])}
        self.kinds = mod_kinds.kinds()
        if not self.kinds:
            fail('no kinds read from %s' % mod_kinds.SCRIPT)
        self.tables = [t for w, t in self.kinds if t in self.spec['ee']['tables'] and t in self.spec['aoc']['tables']]
        for t in self.tables:
            for g in ('ee', 'aoc'):
                if t not in files[g]:
                    fail('%s has no %s.dat' % ({'ee': "Empire Earth's install", 'aoc': "Art of Conquest's"}[g], t))
        self.aoc = {t: ModTable(t, self.spec['aoc'], files['aoc'][t]) for t in self.tables}
        self.columns = {t: self.make_columns(t) for t in self.tables}
        self.empty = {(g, t): self.empty_test(g, t) for g in ('ee', 'aoc') for t in self.tables}
        self.roles()
        self.titles()

    def script_word(self, name):
        return {t: w for w, t in self.kinds}[name]

    def base_tables(self):
        return {t: ModTable(t, self.spec['ee'], self.files['ee'][t]) for t in self.tables}

    # ---- empty rows: the retail files' empty-row record, or a row the game sees as the table's empty row
    def empty_test(self, g, name):
        spec = self.empty_spec[g]
        tspec = spec['tables'][name]
        st = spec['structs'][tspec['struct']]
        tmpl = binfmt.retail_template(binfmt.parse(name, self.files[g][name], self.spec[g]))
        hole = binfmt.project(st['fields'], binfmt.Row(binfmt.hole_record(tspec, st), [b''] * binfmt.lead_count(tspec),
                                                       []))

        def test(r):
            if any(r.lead) or r.lst:
                return False
            return bytes(r.rec) == tmpl or binfmt.project(st['fields'], binfmt.Row(bytes(r.rec), list(r.lead),
                                                                                   [])) == hole
        return test

    # ---- the columns: what of a row is compared, by Empire Earth's layout and its counterpart in Art of Conquest's
    def make_columns(self, name):
        se, sa = self.spec['ee'], self.spec['aoc']
        fe = {f['name']: f for f in binfmt.exported(se['structs'][se['tables'][name]['struct']]['fields'])}
        fa = {f['name']: f for f in binfmt.exported(sa['structs'][sa['tables'][name]['struct']]['fields'])}
        cols = []
        lead_e, lead_a = se['tables'][name].get('lead') or [], sa['tables'][name].get('lead') or []
        if lead_e != lead_a:
            fail('%s: the two games\' lead strings differ' % name)
        for lead in lead_e:
            first, second, count = lead_spec(lead)
            for n in [first] + ([second] if second else []):
                for k in range(count or 1):
                    cols.append(('lead', n, k))
        for n, f in fe.items():
            a = fa.get(n)
            if a is None:
                continue
            if a['type'] != f['type']:
                fail('%s.%s: %s in one game, %s in the other' % (name, n, f['type'], a['type']))
            if name == TT and n in PREREQUISITE_FIELDS:
                if n == PREREQUISITE_FIELDS[0]:
                    cols.append(('prerequisites', 'prerequisites', 0))
                continue
            if f['type'] == 'str':
                cols.append(('field', n, 0))
                continue
            per = 2 if f['type'] == 'pair_f32' else 1
            for k in range(min(f['count'], a['count']) * per):
                cols.append(('field', n, k))
        if name == TT:
            cols.append(('epoch', 'has_no_epoch', 0))
        if se['tables'][name].get('list'):
            cols.append(('list', se['tables'][name]['list'][0], 0))
        return cols

    def view(self, g, name, t, i):
        """The row's values in the columns' order: what the game sees of it (Art of Conquest's for g == 'aoc')"""
        r = t.rows[i]
        head = name == TT and t.find_group_head(i) == i
        out = []
        for kind, n, k in self.columns[name]:
            if kind == 'lead':
                lead = t.find_lead(n)
                out.append(bytes(r.lead[lead[0] + lead[1] * k]))
            elif kind == 'field':
                f = t.find_field(n)
                if name == TT and n == 'mEpoch' and not head:
                    out.append(None)   # (a tech's: the game goes by the epoch it is listed under)
                elif f['type'] == 'str':
                    out.append(bytes(binfmt.field_value(f, r.rec)[0]))
                else:
                    v = element_raw(f, r.rec, k)
                    # (a string's id: the string, by its key, which the mod's Strings file gives its text; a field
                    # of one value, as the reader reads and writes it by its key)
                    if v > 0 and f['count'] == 1 and f['type'] not in ('f32', 'pair_f32') \
                            and holds_string_id(t, i, n):
                        key = self.string_key(g, v)
                        if key is not None:
                            v = ('key', key)
                    out.append(v)
            elif kind == 'prerequisites':
                # (a tech's: the list a script gave it, else the record's; an epoch's own row: the record's, which
                # EETechTreeEpoch::Load reads, and never a script's list)
                if r.has_own_list and not head:
                    out.append(tuple(r.own_list))
                else:
                    out.append(tuple(v for v in (element_raw(t.find_field(p), r.rec, 0) for p in PREREQUISITE_FIELDS)
                                     if v != 0))
            elif kind == 'epoch':
                if head:
                    out.append(None)
                elif g == 'aoc':
                    # Art of Conquest's EETechTreeNode::Load: none when the record says it is not researched with its
                    # epoch and names no prerequisite
                    out.append(element_raw(t.find_field('mResearchedWithEpoch'), r.rec, 0) == 0 and not any(
                        element_raw(t.find_field(p), r.rec, 0) for p in PREREQUISITE_FIELDS))
                else:
                    out.append(bool(r.own_mark) if r.has_own_mark else False)
            else:
                out.append(tuple(r.lst))
        return out

    # ---- the roles: the base game's rules (the one exe's), and Art of Conquest's for its own units
    def roles(self):
        import unit_roles
        games = {g: unit_roles.Game(g) for g in ('ee', 'aoc')}
        roles = unit_roles.Roles(games)
        problems = roles.problems()
        if problems:
            fail('the roles: ' + '; '.join(problems))
        self.role_names = list(roles.names)
        self.role_ids = list(roles.ids)
        self.category_classes = games['aoc'].category_classes
        evaluators = {g: unit_roles.Evaluator(games[g], roles) for g in games}
        cache = {}

        def rule(g, unit_type, category):
            key = (g, unit_type, category)
            if key not in cache:
                record = {'mUnitType': unit_type, 'mCategory': category, 'class': self.category_classes.get(category)}
                mask = 0
                for k, ident in enumerate(self.role_ids):
                    if evaluators[g](roles.rule(g, ident), record):
                        mask |= 1 << k
                cache[key] = mask
            return cache[key]
        self.rule = rule

    def unit_kind(self, t, i):
        """(unit type, category) of a unit row that the game makes a class of -> None for another row"""
        unit_type = int(t.get(i, 'mUnitType', 0)[1])
        category = int(t.get(i, 'mCategory', 0)[1])
        if unit_type in NO_UNIT_TYPE or category not in self.category_classes:
            return None
        return unit_type, category

    def role_list(self, mask):
        return [n for k, n in enumerate(self.role_names) if mask >> k & 1]

    # ---- the epochs' titles (the strings IDS_EPOCH_NAME_FIRST + the epoch's number of each game): Empire Earth's
    # from the one exe's table (src/Empire Earth/Language/Language.rc), Art of Conquest's from its install's
    # Language.dll when the tables were read from the installs, else from the repository's Art of Conquest
    # Language.rc
    def titles(self):
        import lang_strings
        _, base, aoc = lang_strings.game_strings()
        self.titles_from = lang_strings.AOC_RC.relative_to(ROOT).as_posix()
        if 'language' in self.files:
            aoc = {k: v for k, v in dll_strings(self.files['language']).items() if v}
            self.titles_from = "the Art of Conquest install's Language.dll"
        first = string_id('IDS_EPOCH_NAME_FIRST')
        m = re.search(r'kOriginalEpochCount\s*=\s*EE_AOC_VALUE\((\d+),\s*(\d+)\)',
                      TECH_IDS.read_text(encoding='latin-1'))
        if m is None:   # (the two-game switch stripped: its one value, Empire Earth's, and Art of Conquest's record)
            m = re.search(r'kOriginalEpochCount\s*=\s*(\d+)', TECH_IDS.read_text(encoding='latin-1'))
            counts = {'ee': int(m.group(1)), 'aoc': AOC_EPOCH_COUNT}
        else:
            counts = {'ee': int(m.group(1)), 'aoc': int(m.group(2))}
        self.epoch_titles = {}
        for g, strings in (('ee', base), ('aoc', aoc or {})):
            self.epoch_titles[g] = {k: lang_strings.ansi(strings[first + k]) for k in range(counts[g])
                                    if first + k in strings}
        # the strings' keys (lang_strings.game_keys): Empire Earth's, the one exe's, and Art of Conquest's, of the
        # strings make_files writes the mod's Strings file of
        self.string_keys = {g: {sid: key.encode('latin-1') for sid, key in lang_strings.game_keys(strings, n).items()}
                            for g, strings, n in (('ee', base, 0), ('aoc', aoc or {}, 1))}
        self.first_new_string = max(base) + 1
        self.strings = None

    def read_mod_strings(self, folder):
        """The strings as the game's reader has them once it has read the mod's Strings file (folder/Strings/0409.txt,
        which make_files writes; none when it is not there)"""
        path = pathlib.Path(folder) / STRINGS_FILE
        keys = strings_file_keys(path) if path.is_file() else {}
        self.strings = Strings(self.string_keys['ee'], keys, self.first_new_string)

    def aoc_categories(self):
        """Art of Conquest's civilization categories in their order: (name, its row; None for its native module's)"""
        t = self.aoc[CATEGORIES]
        out = [(t.get(i, 'label', 0)[1], i) for i in range(len(t.rows)) if int(t.get(i, 'mIndex', 0)[1]) > 0]
        return out + [(n.encode('latin-1'), None) for n in MODULE_CATEGORIES]

    def script(self):
        """A model of the reader on Empire Earth's tables, as a mod's script starts on them"""
        if self.strings is None:
            fail("the mod's strings are not read (read_mod_strings)")
        return ModScript(self.base_tables(), self.kinds, self.role_names, lambda u, c: self.rule('ee', u, c),
                         self.strings)

    def string_key(self, g, sid):
        """The key of the string of that id in the game g (the one exe's, with the mod's new ones, for 'ee') -> None"""
        if g == 'aoc':
            return self.string_keys['aoc'].get(sid)
        return self.strings.key_of(sid) if self.strings is not None else self.string_keys['ee'].get(sid)

    def epoch_title(self, g, script, number, name):
        if g == 'ee':
            if number in script.epoch_names:
                return script.epoch_names[number]
            return self.epoch_titles['ee'].get(number, name)
        return self.epoch_titles['aoc'].get(number, name)


def places(name, t):
    """[(place, row index)]: a row's index, or in the tech tree "<epoch>:epoch" and "<epoch>:<slot>" """
    if name != TT:
        return [(str(i), i) for i in range(len(t.rows))]
    out, group, slot = [], -1, 0
    for i, r in enumerate(t.rows):
        if r.head:
            group += 1
            slot = 0
            out.append(('%d:epoch' % group, i))
        else:
            out.append(('%d:%d' % (group, slot), i))
            slot += 1
    return out


def column_key(col, t):
    kind, n, k = col
    if kind in ('prerequisites', 'epoch', 'list'):
        return n
    if kind == 'lead':
        return n if t.find_lead(n)[2] == 1 else '%s[%d]' % (n, k)
    f = t.find_field(n)
    count = 1 if f['type'] == 'str' else f['count'] * (2 if f['type'] == 'pair_f32' else 1)
    return n if count == 1 else '%s[%d]' % (n, k)


def row_differences(games, script, name, t, i, a, k):
    """{column: (the result's value, Art of Conquest's)} of row i of the result and row k of Art of Conquest's"""
    out = {}
    if games.empty[('ee', name)](t.rows[i]) and games.empty[('aoc', name)](a.rows[k]):
        return out
    for col, x, y in zip(games.columns[name], games.view('ee', name, t, i), games.view('aoc', name, a, k)):
        if x != y:
            out[column_key(col, t)] = (x, y)
    if name == OBJECTS:
        kind = games.unit_kind(a, k)
        if kind is not None:
            mine = script.roles_of(int(t.get(i, 'mUnitType', 0)[1]), int(t.get(i, 'mCategory', 0)[1]))
            theirs = games.rule('aoc', *kind)
            if mine != theirs:
                out['roles'] = (tuple(games.role_list(mine)), tuple(games.role_list(theirs)))
    if name == TT and a.rows[k].head and t.rows[i].head:
        number = int(a.get(k, 'mID', 0)[1])
        mine = games.epoch_title('ee', script, int(t.get(i, 'mID', 0)[1]), epoch_name_from_label(t.row_name(i)))
        theirs = games.epoch_title('aoc', script, number, epoch_name_from_label(a.row_name(k)))
        if mine != theirs:
            out['title'] = (mine, theirs)
    return out


def shifts_of(cells):
    """{(table, epoch or None): the places of Art of Conquest's table whose rows the file could not make}, from the
    cells' reasons"""
    out = collections.defaultdict(set)
    for (name, place, col), reason in cells.items():
        if col == 'row' and reason in ('unmade', 'no_name_field'):
            out[(name, place.split(':')[0] if name == TT else None)].add(place)
    return out


def differences(games, script, shifts):
    """{(table, place, column): (the result's value, Art of Conquest's)}: every cell where the tables a script left
    differ from Art of Conquest's, as the game sees them, a row compared with the row at its place; 'row' for a place
    one of them lacks, 'roles' for a unit class's roles, 'title' for an epoch's. From a place of shifts on (a row the
    file could not make) a row of Art of Conquest's is compared with the result's first row of its name from there:
    'place' where that row stands at another place, 'row' where there is none, 'extra row' for a row of the result
    that stands for none"""
    script.make_civilizations()   # (the tables as the game has them once its categories loaded)
    out = {}
    for name in games.tables:
        t, a = script.tables[name], games.aoc[name]
        pt, pa = dict(places(name, t)), dict(places(name, a))
        starts = {group: min(unmade, key=place_order) for (n, group), unmade in shifts.items() if n == name}
        unmade = {p for (n, _), left in shifts.items() if n == name for p in left}

        def shifted(place):
            first = starts.get(place.split(':')[0] if name == TT else None)
            return first is not None and place_order(place) >= place_order(first)
        matched, spare = {}, set()
        if starts:
            # (a row by its name; an empty row of Art of Conquest's with no name by the next row of the result with
            # none, one with no name that is not empty by none)
            def key(g, x, i):
                n = x.row_name(i)
                if n[:1] != b'#':
                    return n.lower()
                return b'#' if g == 'ee' or games.empty[(g, name)](x.rows[i]) else None
            free = collections.defaultdict(list)
            for place, i in places(name, t):
                if shifted(place):
                    free[key('ee', t, i)].append(place)
            for place, k in places(name, a):
                n = key('aoc', a, k)
                if shifted(place) and place not in unmade and n is not None and free.get(n):
                    matched[place] = free[n].pop(0)
            spare = {p for left in free.values() for p in left}
        for place in sorted(set(pt) | set(pa), key=place_order):
            i, k = pt.get(place), pa.get(place)
            if shifted(place):
                if place in spare:
                    out[(name, place, 'extra row')] = ('present', 'none')
                if k is None:
                    continue
                if place not in matched:
                    out[(name, place, 'row')] = ('absent', 'present')
                    continue
                if matched[place] != place:
                    out[(name, place, 'place')] = (matched[place], place)
                i = pt[matched[place]]
            elif i is None or k is None:
                out[(name, place, 'row')] = ('absent' if i is None else 'present', 'absent' if k is None else 'present')
                continue
            for col, xy in row_differences(games, script, name, t, i, a, k).items():
                out[(name, place, col)] = xy
    return out


def place_order(place):
    return tuple(-1 if p == 'epoch' else int(p) for p in place.split(':'))


# ---------------------------------------------------------------- the generator

class Maker:
    """Writes the statements, each applied to the model as it is written (the file is parsed back and run, so what the
    model holds is what the text does), and keeps the reason of every cell it does not write"""

    def __init__(self, games):
        self.games = games
        self.script = games.script()
        self.lines = []
        self.reasons = {}            # (table, place, column) -> reason
        self.blocks = collections.defaultdict(collections.Counter)
        self.by_place = collections.defaultdict(collections.Counter)    # kind -> statements on a "#<place>" ...
        self.numbers = collections.Counter()
        self.number_kinds = collections.Counter()
        self.strings_by_key = collections.Counter()   # kind -> the strings' ids written as their keys
        self.statements = 0

    # ---- writing
    def emit(self, text):
        for s in parse_file(text.encode('latin-1'), self.games.kinds):
            self.script.run(s)
            self.statements += 1
            # (the rows named by place: a statement on one, a based_on that copies one)
            target = s[1] if s[0] in ('block', 'assign') else (('kind',) + s[1:3] if s[0] == 'remove' else None)
            if target is None or target[0] != 'kind':
                continue
            if target[2][:1] == b'#':
                self.by_place[target[1]]['statements'] += 1
            if s[0] == 'block' and isinstance(s[2].items.get(b'based_on'), bytes) \
                    and s[2].items[b'based_on'][:1] == b'#':
                self.by_place[target[1]]['based_on'] += 1
        self.lines.append(text)

    def address(self, t, i):
        name = t.row_name(i)
        if t.find_row(name) != i:
            name = b'#%d' % i
        return name

    def thing(self, t, i):
        if t.name == TT and t.rows[i].head:
            return lua_epoch(self.script.epoch_name_of(t, i))
        return '%s %s' % (self.script.words[t.name], lua_string(self.address(t, i)))

    @staticmethod
    def block_text(head, entries):
        if not entries:
            return head + ' {}'
        if len(entries) == 1 and len(head) + len(entries[0][0]) + len(entries[0][1]) < 100:
            return '%s { %s = %s }' % (head, entries[0][0], entries[0][1])
        w = max(len(n) for n, _ in entries)
        return head + ' {\n' + ''.join('    %s = %s,\n' % (n.ljust(w), v) for n, v in entries) + '}'

    def value_text(self, name, f, raw, key, word):
        """A record value as the Lua the reader takes for the field -> None (with the cell's reason) when it takes
        none"""
        kind = f['type']
        if kind == 'str':
            return lua_string(raw)
        if kind in ('f32', 'pair_f32'):
            text = lua_f32(raw)
            if text is None:
                self.reasons[key] = 'not_a_number'
                return None
            self.count_number(word, name, 'float')
            return text
        if kind == 'bool':
            if raw in (0, 1):
                return 'true' if raw else 'false'
            self.reasons[key] = 'range'
            return None
        self.count_number(word, name, 'whole')
        return str(raw)

    def string_text(self, name, a, k, n, value, key):
        """A string's id of Art of Conquest's row k, as the reader takes it: its key -> None for a value that is no
        string's id (written as a number), '' (with the cell's reason) where the reader takes none"""
        s = self.script.strings
        if isinstance(value, tuple):
            sid = s.find(value[1])
            if sid < 0:
                self.reasons[key] = 'string_key'
                return ''
            if name == CONTROLS and n in STRING_RUN and s.is_new(sid):
                begin, end = (int(a.get(k, f, 0)[1]) for f in STRING_RUN)
                if end > 0 and end != begin:
                    self.reasons[key] = 'string_run'
                    return ''
            self.count_string(name)
            return lua_string(value[1])
        if value > 0 and holds_string_id(a, k, n) and s.key_of(value) is not None:
            self.reasons[key] = 'string_number'
            return ''
        return None

    def count_string(self, name):
        self.strings_by_key[self.script.words[name]] += 1

    def count_number(self, word, name, kind, count=1):
        self.numbers['%s.%s' % (word, mod_kinds.make_field_name(name))] += count
        self.number_kinds[kind] += count

    def epoch_of_number(self, number):
        """The epoch whose number this is -> its Lua, None when none is"""
        t = self.script.tables[TT]
        heads = [i for i in range(len(t.rows)) if t.rows[i].head and int(t.get(i, 'mID', 0)[1]) == number]
        return lua_epoch(self.script.epoch_name_of(t, heads[0])) if len(heads) == 1 else None

    def prerequisite_text(self, t, values, final_ids):
        out = []
        for v in values:
            rows = [i for i in range(len(t.rows)) if int(t.get(i, 'mID', 0)[1]) == v]
            if len(rows) == 1 and final_ids.get(t.rows[rows[0]].serial) == v:
                name = t.row_name(rows[0])
                if t.find_row(name) == rows[0] and name[:1] != b'#':
                    out.append(lua_string(name))
                    continue
            out.append(str(v))
        return '{ ' + ', '.join(out) + ' }' if out else '{}'

    # ---- one row: the block that makes it equal to the other game's
    def row_entries(self, name, t, i, a, k, place, new):
        """-> (block entries, statements after the block); the reasons of what it cannot write kept"""
        g = self.games
        word = self.script.words[name]
        cols = g.columns[name]
        mine, theirs = g.view('ee', name, t, i), g.view('aoc', name, a, k)
        name_field = self.script.name_field(t)
        head = name == TT and t.rows[i].head
        entries, after, rename = [], [], []
        changed = collections.OrderedDict()
        for col, x, y in zip(cols, mine, theirs):
            if x != y:
                changed.setdefault((col[0], col[1]), []).append((col, y))
        this = None if new else self.thing(t, i)
        if head:
            number = int(a.get(k, 'mID', 0)[1])
            label = epoch_name_from_label(a.row_name(k))
            theirs_title = g.epoch_title('aoc', self.script, number, label)
            if g.epoch_title('ee', self.script, int(t.get(i, 'mID', 0)[1]), label) != theirs_title:
                entries.append(('title', lua_string(theirs_title)))
        for (kind, n), items in changed.items():
            if kind == 'lead':
                lead = t.find_lead(n)
                values = [(c[2], y) for c, y in items]
                if lead[2] == 1:
                    text = lua_string(values[0][1])
                else:
                    text = self.places_text([(p, lua_string(y)) for p, y in values])
                entries.append((mod_kinds.make_field_name(n), text))
                continue
            if kind == 'list':
                values = [str(self.list_value(t, v)) for v in items[0][1]]
                entries.append((mod_kinds.make_field_name(n), '{ ' + ', '.join(values) + ' }' if values else '{}'))
                self.count_number(word, n, 'whole', len(values))
                continue
            if kind == 'prerequisites':
                entries.append(('prerequisites', self.prerequisite_text(t, items[0][1], self.final_ids)))
                continue
            if kind == 'epoch':
                if items[0][1]:
                    after.append('epoch = nil')
                else:
                    entries.append(('epoch', lua_epoch(self.script.epoch_name_of(t, t.find_group_head(i)))))
                continue
            f = t.find_field(n)
            keys = [(name, place, column_key(c, t)) for c, _ in items]
            if name_field and n.lower() == name_field.lower():
                # (the last statement on the row: the ones before it name it by its old name; an epoch keeps its
                # internal name)
                if head and epoch_name_from_label(items[0][1]) != self.script.epoch_name_of(t, i):
                    self.reasons[keys[0]] = 'epoch_name'
                else:
                    rename.append('%s = %s' % (mod_kinds.make_field_name(n), lua_string(items[0][1])))
                continue
            if head and n in EPOCH_NUMBERS:
                for key in keys:
                    self.reasons[key] = 'epoch_number'
                continue
            if name == TT and n == 'mObsoleteEpoch':
                v = items[0][1]
                if v == t.count_groups():
                    after.append('obsolete = nil')
                elif self.epoch_of_number(v):
                    entries.append(('obsolete', self.epoch_of_number(v)))
                else:
                    self.reasons[keys[0]] = 'not_an_epoch'
                continue
            if name == OBJECTS and n == 'mEpoch':
                v = items[0][1]   # (the record counts from 1, 0 for none)
                if v == 0:
                    after.append('epoch = nil')
                elif self.epoch_of_number(v - 1):
                    entries.append(('epoch', self.epoch_of_number(v - 1)))
                else:
                    self.reasons[keys[0]] = 'not_an_epoch'
                continue
            count = t.field_count(i, n)
            if count == 1:
                text = None
                if f['type'] not in ('str', 'f32', 'pair_f32'):
                    text = self.string_text(name, a, k, n, items[0][1], keys[0])
                if text is None:
                    text = self.value_text(n, f, items[0][1], keys[0], word)
                if text:
                    entries.append((mod_kinds.make_field_name(n), text))
                continue
            values = []
            for (c, y), key in zip(items, keys):
                text = self.value_text(n, f, y, key, word)
                if text is not None:
                    values.append((c[2], text))
            if values:
                entries.append((mod_kinds.make_field_name(n), self.places_text(values)))
        return entries, after + rename, this

    @staticmethod
    def places_text(values):
        """{ a, b } for the places from the first, else { [k] = v, ... }"""
        if [p for p, _ in values] == list(range(len(values))):
            return '{ ' + ', '.join(v for _, v in values) + ' }'
        return '{ ' + ', '.join('[%d] = %s' % (p + 1, v) for p, v in values) + ' }'

    def list_value(self, t, v):
        return v - (1 << 32) if t.list_signed and v >= 1 << 31 else v

    def roles_entry(self, t, i, a, k, unit_type, place):
        """The roles a unit's block says, when the base game's rules (and what is set) give it others -> None"""
        kind = self.games.unit_kind(a, k)
        if kind is None:
            return None
        want = self.games.rule('aoc', *kind)
        category = int(a.get(k, 'mCategory', 0)[1])
        if self.script.roles_of(unit_type, category) == want:
            return None
        if unit_type in NO_UNIT_TYPE or any(j != i and int(t.get(j, 'mUnitType', 0)[1]) == unit_type
                                            for j in range(len(t.rows))):
            self.reasons[(OBJECTS, place, 'roles')] = 'roles_shared'
            return None
        names = self.games.role_list(want)
        return '{ ' + ', '.join(lua_string(n.encode('latin-1')) for n in names) + ' }' if names else '{}'

    def write_row(self, name, t, i, a, k, place):
        """The block (and the assignments after it) that make row i equal to the other game's row k -> whether it
        wrote any"""
        entries, after, this = self.row_entries(name, t, i, a, k, place, False)
        if name == OBJECTS:
            unit_type = int(a.get(k, 'mUnitType', 0)[1])
            roles = self.roles_entry(t, i, a, k, unit_type, place)
            if roles is not None:
                entries.append(('roles', roles))
        if entries:
            self.emit(self.block_text(this, entries))
        for line in after:
            self.emit('%s.%s' % (this, line))
        return bool(entries or after)

    # ---- the whole difference
    def make(self):
        g = self.games
        s = self.script
        self.final_ids = {}
        self.emit('-- %s as a mod: its db tables as changes to Empire Earth\'s, in syntax B (src/Empire Earth/Mods/'
                  'EEModScript.cpp).' % mod_value('Name'))
        self.emit('-- Made by tools/data_mod.py on this machine from the two games\' installs: it is never kept in the '
                  'repository.')
        self.epochs()
        for name in g.tables:
            t, a = s.tables[name], g.aoc[name]
            word = s.words[name]
            self.emit('')
            self.emit('-- %s (%s)' % (word, name))
            ids = self.ids_after(name)
            self.final_ids = ids
            changed = removed = made = 0
            pa = places(name, a)
            pt = dict(places(name, t))
            # the places both have: changes and removals (no row moves, so a place is a place throughout)
            for place, k in pa:
                i = pt.get(place)
                if i is None:
                    continue
                if g.empty[('ee', name)](t.rows[i]) and g.empty[('aoc', name)](a.rows[k]):
                    continue
                if g.empty[('aoc', name)](a.rows[k]) and not g.empty[('ee', name)](t.rows[i]) and t.hole is not None:
                    self.emit('%s:remove()' % self.thing(t, i))
                    removed += 1
                    if not g.empty[('ee', name)](t.rows[i]):
                        changed += self.write_row(name, t, i, a, k, place)
                    continue
                changed += self.write_row(name, t, i, a, k, place)
            # the new rows, in their order
            self._views = {}
            for place, k in pa:
                if place in pt or place.endswith(':epoch'):
                    continue
                why = self.unmade_reason(t, a, place)
                if why:
                    self.reasons[(name, place, 'row')] = why
                    continue
                if g.empty[('aoc', name)](a.rows[k]) and t.hole is not None:
                    self.make_empty(name, t, place)
                elif name == PREMADE:
                    self.declare_civilization(a, k)
                else:
                    self.make_row(name, t, a, k, place)
                made += 1
            self.blocks[word].update({'changed': changed, 'removed': removed, 'new': made})
        self.code_numbers()
        return '\n'.join(self.lines) + '\n'

    def declare_civilization(self, a, k):
        """A premade civilization of Art of Conquest's that Empire Earth has not: declared as any mod declares one
        (ee.add_civilization), its upgrades by name from its civilization file, which the mod then does not ship
        (make_files): a mod's category's number depends on the mods that run"""
        name = a.get(k, 'mFileName', 0)[1]
        what = 'the premade civilization %s' % name.decode('latin-1')
        data = self.games.files['civilizations'].get(name.decode('latin-1').lower() + '.civ')
        if data is None:
            fail("%s: Art of Conquest has no file of it (Data\\Civilizations)" % what)
        n = struct.unpack_from('<I', data, 0)[0]
        count = struct.unpack_from('<I', data, 4 + n)[0]
        categories = [c for c, _ in self.games.aoc_categories()]
        upgrades = []
        for u in struct.unpack_from('<%dI' % count, data, 8 + n):
            c, i = u >> 6, u & 0x3f
            level = self.script.strings.key_of(CIV_BONUS_BASE + i if i <= 0x25 else CIV_POWER_BASE + i)
            if c >= len(categories) or level is None:
                fail('%s: its upgrade %d names no category or no level' % (what, u))
            upgrades.append('        { %s, %s },' % (lua_string(categories[c]), lua_string(level)))
        keys = []
        for field in ('mNameID', 'mEraNameID'):
            key = self.games.string_key('aoc', int(a.get(k, field, 0)[1]))
            if key is None:
                fail('%s: its %s is no string with a key' % (what, field))
            keys.append(lua_string(key))
        self.emit('ee.add_civilization(%s, {\n    name = %s,\n    era = %s,\n    upgrades = {\n%s\n    },\n})'
                  % (lua_string(name), keys[0], keys[1], '\n'.join(upgrades)))

    def code_numbers(self):
        """The numbers of the mod's game's code that no table of it holds, on its units as the reader's own numbers
        (CODE_NUMBERS): unit "Name".field = value"""
        t = self.script.tables[OBJECTS]
        self.emit('')
        self.emit("-- numbers its code has that no table holds (the units' own numbers: EEModTable.cpp)")
        for unit_type, field, value, where in CODE_NUMBERS:
            i = next((i for i in range(len(t.rows)) if int(t.get(i, 'mUnitType', 0)[1]) == unit_type), -1)
            if i < 0:
                self.reasons[(OBJECTS, 'unit type %d' % unit_type, field)] = 'no unit of that unit type'
                continue
            t.set(i, field, 0, ('n', float(value)))
            self.emit('-- ' + where)
            self.emit('%s.%s = %g' % (self.thing(t, i), field, value))
        t = self.script.tables[TT]
        for tech, field, value, where in TECH_CODE_NUMBERS:
            i = next((i for i in range(len(t.rows)) if int(t.get(i, 'mID', 0)[1]) == tech), -1)
            if i < 0:
                self.reasons[(TT, 'technology %d' % tech, field)] = 'no technology of that id'
                continue
            t.set(i, field, 0, ('n', float(value)))
            self.emit('-- ' + where)
            self.emit('%s.%s = %g' % (self.thing(t, i), field, value))
        # a unit's record's fields Empire Earth's record has not (its accessors, ee/EEUnitClassRecord.h), where not 0
        t, a = self.script.tables[OBJECTS], self.games.aoc[OBJECTS]
        self.emit("-- its units' fields that Empire Earth's record has not (their records' fields)")
        for field, name in RECORD_NUMBERS:
            for k in range(len(a.rows)):
                value = a.get(k, field, 0)[1]
                if not value:
                    continue
                unit_type = int(a.get(k, 'mUnitType', 0)[1])
                i = next((i for i in range(len(t.rows)) if int(t.get(i, 'mUnitType', 0)[1]) == unit_type), -1)
                if i < 0:
                    self.reasons[(OBJECTS, 'unit type %d' % unit_type, name)] = 'no unit of that unit type'
                    continue
                t.set(i, name, 0, ('n', float(value)))
                self.emit('%s.%s = %g' % (self.thing(t, i), name, value))
        # an effect's run_on_load: its record's field (Empire Earth's record has none), where it is not the game's own
        # rule, 1 (EEEventEffect::RunsOnLoad)
        t, a = self.script.tables[EFFECTS], self.games.aoc[EFFECTS]
        self.emit("-- the effects that do not run while a saved game loads (their records' run-on-load field)")
        for k in range(min(len(a.rows), len(t.rows))):
            value = int(a.get(k, 'mRunOnLoad', 0)[1])
            if value != 1:
                t.set(k, 'run_on_load', 0, ('n', float(value)))
                self.emit('%s.run_on_load = %d' % (self.thing(t, k), value))

    def ids_after(self, name):
        """{serial: the tech id the row will have}: the rows of the base table whose place both games have, by the
        other game's id there (a prerequisite by name must find the id it stands for when the file has run)"""
        out = {}
        if name != TT:
            return out
        t, a = self.script.tables[name], self.games.aoc[name]
        pa = dict(places(name, a))
        for place, i in places(name, t):
            k = pa.get(place)
            if k is not None:
                out[t.rows[i].serial] = int(a.get(k, 'mID', 0)[1])
        return out

    def unmade_reason(self, t, a, place):
        if t.name == TT and int(place.split(':')[0]) >= t.count_groups():
            return 'unmade'
        return None

    def made_name(self, t, a, k, place):
        """(the name a new row is made by, the name it is to have): its own where the reader makes a row by it, else
        "<the mod's id> <place>", renamed after"""
        if self.script.name_field(t) is None:
            # (a table whose rows have no name: by the place it takes, its end)
            return b'#%d' % len(t.rows), None
        own = a.get(k, self.script.name_field(t), 0)[1]
        if own and own[:1] != b'#' and t.find_row(own) < 0:
            return own, own
        return self.place_name(t, place), own

    @staticmethod
    def place_name(t, place):
        made = b'%s %s' % (mod_value('Id').encode('latin-1'), place.encode('latin-1'))
        while t.find_row(made) >= 0:
            made += b'+'
        return made

    def make_empty(self, name, t, place):
        """A new empty row of a table whose empty row is a record: a row made at its place and taken out, which
        leaves the record there"""
        made = self.place_name(t, place) if self.script.name_field(t) is not None else b'#%d' % len(t.rows)
        entries = []
        if name == TT:
            heads = [j for j in range(len(t.rows)) if t.rows[j].head]
            target = heads[int(place.split(':')[0])]
            end = target + 1
            while end < len(t.rows) and not t.rows[end].head:
                end += 1
            source = end - 1 if end - 1 > target else heads[0] + 1
            if t.find_group_head(source) != target:
                entries.append(('epoch', lua_epoch(self.script.epoch_name_of(t, target))))
        else:
            source = len(t.rows) - 1
            while source > 0 and self.games.empty[('ee', name)](t.rows[source]):
                source -= 1
        head = '%s %s' % (self.script.words[name], lua_string(made))
        self.emit(self.block_text(head, [('based_on', lua_string(self.address(t, source)))] + entries))
        self.emit('%s:remove()' % head)

    def make_row(self, name, t, a, k, place):
        """A new row: a copy of the row of the table it differs from least, then its block"""
        g = self.games
        theirs = g.view('aoc', name, a, k)
        empty = g.empty[('aoc', name)](a.rows[k])
        best, best_count = None, None
        for j in range(len(t.rows)):
            if name == TT and t.rows[j].head:
                continue
            if g.empty[('ee', name)](t.rows[j]) and not empty:
                continue
            mine = self.view_cache(name, t, j)
            n = sum(1 for x, y in zip(mine, theirs) if x != y)
            if best_count is None or n < best_count:
                best, best_count = j, n
                if n == 0:
                    break
        if best is None:
            fail('%s: no row to make the new row %s a copy of' % (name, place))
        source = self.address(t, best)
        made, _ = self.made_name(t, a, k, place)
        head = '%s %s' % (self.script.words[name], lua_string(made))
        # the copy as the reader makes it (taken back below): the block is what differs from that copy, and its own
        # name when it was made by another
        at = t.add_row(best, -1)
        if self.script.name_field(t) is not None:
            e = t.set(at, self.script.name_field(t), 0, ('t', made))
            if e:
                fail('%s: %s' % (head, e))
        entries, after, _ = self.row_entries(name, t, at, a, k, place, True)
        if name == TT:
            heads = [j for j in range(len(t.rows)) if t.rows[j].head]
            target = heads[int(place.split(':')[0])]
            if t.find_group_head(at) != target:
                entries = [x for x in entries if x[0] != 'epoch']
                entries.insert(0, ('epoch', lua_epoch(self.script.epoch_name_of(t, target))))
                # (the epoch given moves it, and gives it one: a tech with none is given none after)
                none = theirs[[c[0] for c in g.columns[name]].index('epoch')]
                if none and 'epoch = nil' not in after:
                    after.insert(0, 'epoch = nil')
        roles = None
        if name == OBJECTS:
            roles = (int(a.get(k, 'mUnitType', 0)[1]), int(a.get(k, 'mCategory', 0)[1]))
        t.take_back_row(at)
        if roles is not None:
            want = None
            kind = g.unit_kind(a, k)
            if kind is not None:
                want = g.rule('aoc', *kind)
            if want is not None and self.script.roles_of(*roles) != want:
                if roles[0] in NO_UNIT_TYPE or any(int(t.get(j, 'mUnitType', 0)[1]) == roles[0]
                                                   for j in range(len(t.rows))):
                    self.reasons[(OBJECTS, place, 'roles')] = 'roles_shared'
                else:
                    names = g.role_list(want)
                    entries.append(('roles', '{ ' + ', '.join(lua_string(n.encode('latin-1')) for n in names) + ' }'
                                    if names else '{}'))
        entries.insert(0, ('based_on', lua_string(source)))
        self.emit(self.block_text(head, entries))
        for line in after:
            self.emit('%s.%s' % (head, line))

    def view_cache(self, name, t, j):
        """A row's view while the new rows of its table are made (no row of the table changes then but the new one,
        which is looked at only once its statements have run)"""
        key = t.rows[j].serial
        if key not in self._views:
            self._views[key] = self.games.view('ee', name, t, j)
        return self._views[key]

    def epochs(self):
        """The other game's epochs past the base game's, each after the epoch before it in that game's chain"""
        g = self.games
        t, a = self.script.tables[TT], g.aoc[TT]
        base = t.count_groups()
        heads = [k for k in range(len(a.rows)) if a.rows[k].head]
        for group, k in enumerate(heads):
            if group < base:
                continue
            number = int(a.get(k, 'mID', 0)[1])
            name = epoch_name_from_label(a.row_name(k))
            before = [j for j in heads if int(a.get(j, 'mNextEpoch', 0)[1]) == number and j != k]
            title = g.epoch_title('aoc', self.script, number, name)
            if not before:
                self.reasons[(TT, '%d:epoch' % group, 'row')] = 'unmade'
                continue
            after = lua_epoch(epoch_name_from_label(a.row_name(before[0])))
            self.emit('')
            self.emit('ee.epochs.add(%s, %s, { after = %s })' % (lua_string(name), lua_string(title), after))
            self.blocks['epoch']['new'] += 1

    # ---- what is not written, and why
    def account(self):
        """Every cell that differs once the file has run, with its reason; a cell with none is the tool's error"""
        diffs = differences(self.games, self.script, shifts_of(self.reasons))
        cells, unexplained = {}, []
        for key in sorted(diffs, key=lambda x: (x[0], place_order(x[1]), x[2])):
            reason = self.reasons.get(key)
            if reason is None and key[2] == 'place':
                reason = 'off_place'
            if reason is None:
                unexplained.append(key)
            else:
                cells[key] = reason
        return diffs, cells, unexplained


# ---------------------------------------------------------------- what the layouts hold apart

def own_place_fields(games):
    """The fields that hold their row's own place in every row of Art of Conquest's table (an own number a modder
    should never write; the reader does not give one): ["kind.field"]"""
    out = []
    for name in games.tables:
        if name == TT:
            continue
        a = games.aoc[name]
        full = [i for i in range(len(a.rows)) if not games.empty[('aoc', name)](a.rows[i])]
        for f in a.fields:
            if f['type'] in ('str', 'f32', 'pair_f32') or f['count'] != 1 or len(full) < 2:
                continue
            if all(element_raw(f, a.rows[i].rec, 0) == i for i in full):
                out.append('%s.%s' % (games.script_word(name), mod_kinds.make_field_name(f['name'])))
    return out


def layout_notes(games):
    """What of Art of Conquest's tables Empire Earth's layout has no place for, counted from its tables"""
    se, sa = games.spec['ee'], games.spec['aoc']
    notes = {'closed': {}, 'aoc_only_fields': {}, 'base_only_fields': [], 'longer_arrays': {}, 'outside_layouts': []}
    for name in sorted(sa['tables']):
        if name not in se['tables']:
            data = games.files['aoc'].get(name)
            rows = len(ModTable(name, sa, data).rows) if data is not None else 0
            notes['closed'][name] = {'rows': rows, 'why': mod_kinds.CLOSED.get(name, 'not a table of Empire '
                                                                                     "Earth's layout")}
    for name in games.tables:
        fe = {f['name']: f for f in binfmt.exported(se['structs'][se['tables'][name]['struct']]['fields'])}
        fa = {f['name']: f for f in binfmt.exported(sa['structs'][sa['tables'][name]['struct']]['fields'])}
        a = games.aoc[name]
        full = [i for i in range(len(a.rows)) if not games.empty[('aoc', name)](a.rows[i])]
        for n, f in fa.items():
            per = 2 if f['type'] == 'pair_f32' else 1
            if n not in fe:
                values = collections.Counter(tuple(element_raw(f, a.rows[i].rec, x) for x in range(f['count'] * per))
                                             if f['type'] != 'str' else bytes(binfmt.field_value(f, a.rows[i].rec)[0])
                                             for i in full)
                zero = tuple([0] * (f['count'] * per)) if f['type'] != 'str' else b''
                notes['aoc_only_fields']['%s.%s' % (name, n)] = {
                    'rows': len(full), 'not_zero': sum(c for v, c in values.items() if v != zero),
                    'distinct_values': len(values)}
                if '%s.%s' % (name, n) in READ_AS:
                    notes['aoc_only_fields']['%s.%s' % (name, n)]['read_as'] = READ_AS['%s.%s' % (name, n)]
            elif f['type'] != 'str' and f['count'] > fe[n]['count']:
                extra = sum(1 for i in full for x in range(fe[n]['count'] * per, f['count'] * per)
                            if element_raw(f, a.rows[i].rec, x) != 0)
                notes['longer_arrays']['%s.%s' % (name, n)] = {'base_values': fe[n]['count'] * per,
                                                                'aoc_values': f['count'] * per,
                                                                'values_past_the_base_count_not_zero': extra}
        for n in fe:
            if n not in fa:
                notes['base_only_fields'].append('%s.%s' % (name, n))
    known = set(se['tables']) | set(sa['tables'])
    notes['outside_layouts'] = sorted(s for s in games.files['aoc'] if s not in known)
    if TT in games.tables:
        a = games.aoc[TT]
        f1, f2 = a.find_field('mAvailableWithEpoch'), a.find_field('mResearchedWithEpoch')
        if f1 and f2:
            notes['available_with_epoch_unlike_researched_with_epoch'] = sum(
                1 for i, r in enumerate(a.rows) if not r.head and not games.empty[('aoc', TT)](r)
                and element_raw(f1, r.rec, 0) != element_raw(f2, r.rec, 0))
    return notes


# ---------------------------------------------------------------- make, check

def report_path(out):
    out = pathlib.Path(out)
    return out.parent / (out.name + '.data.json')


_MOD_VALUES = {}


def mod_value(key):
    """The value of key in the [Mod] section of the mod's mod.ini (MOD['ini']) as the game reads it (EEModIniFile:
    the first [Mod] section, the first line of that key, either in any case, ; and # lines skipped, the value
    trimmed; as tools/build.py mod_ini_value); fails when it has none"""
    key = key.lower()
    if key not in _MOD_VALUES:
        try:
            lines = MOD['ini'].read_text(encoding='latin-1').split('\n')
        except OSError:
            fail('%s cannot be read: the mod has no mod.ini' % MOD['ini'])
        section = None
        seen_mod = False
        for line in lines:
            line = line.strip(' \t\r\n')
            if not line or line[0] in ';#':
                continue
            if line[0] == '[' and line[-1] == ']':
                section = line[1:-1].strip(' \t\r\n').lower()
                if section == 'mod' and seen_mod:
                    section = 'mod (again)'   # (the game reads the first only)
                seen_mod = seen_mod or section == 'mod'
                continue
            k, eq, v = line.partition('=')
            if eq and section == 'mod' and k.strip(' \t\r\n').lower() == key:
                _MOD_VALUES[key] = v.strip(' \t\r\n')
                break
        if key not in _MOD_VALUES:
            fail('%s: no [Mod] %s' % (MOD['ini'], key))
    return _MOD_VALUES[key]


def make(out, files, source):
    t0 = time.time()
    games = Games(files)
    games.read_mod_strings(out)
    maker = Maker(games)
    text = maker.make()
    diffs, cells, unexplained = maker.account()
    if unexplained:
        for key in unexplained[:20]:
            print('  %s %s %s: %r' % (key[0], key[1], key[2], diffs[key]))
        fail('%d cells differ once the file has run, and the tool has no reason for them (its error)'
             % len(unexplained))
    out = pathlib.Path(out)
    out.mkdir(parents=True, exist_ok=True)
    (out / 'data.lua').write_bytes(text.encode('latin-1'))
    # (a folder that has its mod.ini keeps it: the build's, beside the mod's native module; one without, where the
    # module was not built, gets the module folder's, which names the module: the game then leaves the mod out, its
    # module missing)
    if not (out / 'mod.ini').is_file():
        (out / 'mod.ini').write_bytes(MOD['ini'].read_bytes())
    by_reason = collections.defaultdict(collections.Counter)
    for (name, _, _), reason in cells.items():
        by_reason[reason][name] += 1
    report = {
        'made': time.strftime('%Y-%m-%d %H:%M:%S'), 'from': source, 'mod': str(out), 'inputs': None,
        'titles_from': games.titles_from,
        'statements': maker.statements, 'lines': text.count('\n'), 'bytes': len(text),
        'blocks': {w: dict(c) for w, c in maker.blocks.items()},
        'not_taken': {r: {'what': REASONS[r], 'cells': sum(c.values()), 'by_table': dict(c)}
                      for r, c in sorted(by_reason.items())},
        'by_place': {'what': 'the rows the file names by their place, "#<place>" (no name of their own, or one '
                             'another row before them has): the statements on such a row, and the based_on that '
                             'copy one, by kind',
                     'statements': sum(c['statements'] for c in maker.by_place.values()),
                     'based_on': sum(c['based_on'] for c in maker.by_place.values()),
                     'by_kind': {w: dict(c) for w, c in sorted(maker.by_place.items())}},
        'strings': {'what': "the strings' ids written as the strings' keys (the reader gives the id of the key: the one "
                            "exe's string, or a new one of the mod's Strings file), by kind",
                    'values': sum(maker.strings_by_key.values()), 'by_kind': dict(sorted(maker.strings_by_key.items()))},
        'numbers': {'what': 'the values written as numbers (a reference to a row, an id, a string id, a code, a '
                            'quantity: the reader takes no name in a number field), by field',
                    'values': sum(maker.numbers.values()), 'whole': maker.number_kinds['whole'],
                    'float': maker.number_kinds['float'], 'by_field': dict(maker.numbers.most_common()),
                    'own_place_fields': own_place_fields(games)},
        'layout': layout_notes(games),
        'cells': [[k[0], k[1], k[2], r] for k, r in sorted(cells.items(), key=lambda x: (x[0][0], place_order(x[0][1]),
                                                                                       x[0][2]))],
    }
    report_path(out).write_text(json.dumps(report, indent=1) + '\n', encoding='utf-8')
    print('data_mod: %s: %d statements, %d lines; %d cells not taken (%s); %d statements on a row named by its '
          'place; %.0f s'
          % (out, maker.statements, report['lines'], len(cells),
             ', '.join('%s %d' % (r, v['cells']) for r, v in report['not_taken'].items()),
             report['by_place']['statements'], time.time() - t0))
    return report


def apply_file(games, text):
    script = games.script()
    for s in parse_file(text, games.kinds):
        script.run(s)
    return script


def prove(games, text, declared):
    """-> None when the file gives Art of Conquest's tables but for exactly the declared cells, else why not"""
    try:
        script = apply_file(games, text)
    except ScriptError as e:
        return 'refused by the reader: %s' % str(e)[:160]
    diffs = differences(games, script, shifts_of(declared))
    got = set(diffs)
    want = set(declared)
    if got == want:
        return None
    extra, missing = sorted(got - want), sorted(want - got)
    why = []
    if extra:
        why.append('%d cells differ that the report does not list (first: %s)' % (len(extra), ' '.join(extra[0])))
    if missing:
        why.append('%d listed cells are equal (first: %s)' % (len(missing), ' '.join(missing[0])))
    return '; '.join(why)


READER = ROOT / 'src' / 'Empire Earth' / 'Mods' / 'EEModScript.cpp'
# The reader's functions with refusals that no statement of a data file reaches, which the model does not follow (every
# other function's refusals are the model's: reader_problems)
NOT_MODELED = {
    'EEModCheckFirstRun': 'a data file runs while the scripts first run',
    'EEModCheckThisMachine': 'a data file asks nothing of the machine',
    'EEModScript_RowGet': 'a data file reads no field',
    'EEModScript_KindGet': 'a data file asks no kind for its rows, count or find',
    'EEModScript_NoGlobal': 'a data file names the kinds and ee only (the parser refuses any other name)',
    'EEModScript_Setting': 'a data file reads no setting',
    'EEModScriptRunFile': 'a data file includes no file',
    'EEModScript_Include': 'a data file includes no file',
    'EEModScript_ModUse': 'a data file uses no folder',
    'EEModScript_On': 'a data file asks for no event',
    'EEModScript_Command': 'a data file declares no command',
    'EEModCheckUIHandler': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIArt': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIControl': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIForm': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIFormatted': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIGroup': 'a data file makes no screen (ee.ui)',
    'EEModScript_UILine': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIOn': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIRange': 'a data file makes no screen (ee.ui)',
    'EEModScript_UISend': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIShowItem': 'a data file makes no screen (ee.ui)',
    'EEModScript_UISize': 'a data file makes no screen (ee.ui)',
    'EEModScript_UITint': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIValue': 'a data file makes no screen (ee.ui)',
    'EEModUIArtLayers': 'a data file makes no screen (ee.ui)',
    'EEModUIArtNumber': 'a data file makes no screen (ee.ui)',
    'EEModUIArtNumbers': 'a data file makes no screen (ee.ui)',
    'EEModUIArtString': 'a data file makes no screen (ee.ui)',
    'EEModUIButtonOf': 'a data file makes no screen (ee.ui)',
    'EEModUILineRect': 'a data file makes no screen (ee.ui)',
    'EEModScript_PropertiesDeclare': 'a data file declares no saved property',
    'EEModScriptFindProperty': 'a data file declares no saved property',
    'EEModScriptSetProperty': 'a data file declares no saved property',
    'EEModCheckPropertyOwner': 'a data file declares no saved property',
    'EEModScript_PropertiesSet': 'a data file declares no saved property',
    'EEModScript_GlobalWritten': 'a data file has no handler',
    'EEModScript_StoreSet': 'a data file keeps nothing in the store',
    'EEModScript_NetConnect': 'a data file opens no connection',
    'EEModScriptOpenConnection': 'a data file opens no connection',
    'EEModScript_NetReceive': 'a data file opens no connection',
    'EEModScript_Text': 'a data file gives no text with ee.text (its strings are in the Strings file)',
    'EEModScriptCheckWhole': 'a data file asks for no player',
    'EEModScript_Player': 'a data file asks for no player',
    'EEModScriptCheckPlayerChange': 'a data file asks for no player',
    'EEModScriptTechnologyState': 'a data file asks for no player',
    'EEModScriptShowTech': 'a data file asks for no player',
    'EEModScript_PlayerConvertUnits': 'a data file asks for no player',
    'EEModScript_PlayerResearch': 'a data file asks for no player',
    'EEModScript_PlayerAvailable': 'a data file asks for no player',
    'EEModScriptResource': 'a data file asks for no player',
    'EEModScript_PlayerResource': 'a data file asks for no player',
    'EEModScript_PlayerSpend': 'a data file asks for no player',
    'EEModScript_PlayerGet': 'a data file asks for no player',
    'EEModScriptCivilizationRefused': 'a data file asks for no player',
    'EEModScript_PlayerAddTag': 'a data file asks for no player',
    'EEModScript_PlayerGiveTrait': 'a data file asks for no player',
    'EEModScript_PlayerReplaceUnit': 'a data file asks for no player',
    'EEModScriptCheckCivilizationDeclaration': "a data file is a simulation mod's, and runs while the scripts first "
                                               "run",
    'EEModScriptUnitClass': 'a data file declares no civilization tag or trait',
    'EEModScriptTag': 'a data file declares no civilization tag or trait',
    'EEModScript_Civilization': 'a data file declares no civilization tag or trait',
    'EEModScript_CivilizationTagReplaceUnit': 'a data file declares no civilization tag or trait',
    'EEModScript_Trait': 'a data file declares no civilization tag or trait',
    'EEModScriptReplacement': 'a data file declares no civilization tag or trait',
    'EEModScriptLookAges': 'a data file declares no civilization tag or trait',
    'EEModScript_CivilizationTagLookOf': 'a data file declares no civilization tag or trait',
    'EEModScriptLook': 'a data file declares no civilization tag or trait',
    'EEModScriptLookModel': 'a data file declares no civilization tag or trait',
    'EEModScript_CivBuilderCategory': 'a data file declares no civilization category',
    'EEModScript_CivBuilderPower': 'a data file declares no civilization category',
    'EEModScriptUnitRow': 'a data file makes no upgrade line and copies no stats (its rows are written out)',
    'EEModApplyStatsOf': 'a data file copies no stats (its rows are written out)',
    'EEModScript_UpgradeLine': 'a data file makes no upgrade line (its rows are written out)',
    'EEModScriptColor': 'a data file lays no texture layer and retextures nothing (drawing only)',
    'EEModScriptTextureLayer': 'a data file lays no texture layer and retextures nothing (drawing only)',
    'EEModScriptTextureLayers': 'a data file lays no texture layer and retextures nothing (drawing only)',
    'EEModScriptRetexture': 'a data file lays no texture layer and retextures nothing (drawing only)',
    'EEModScriptRetextures': 'a data file lays no texture layer and retextures nothing (drawing only)',
    'EEModScript_CivilizationTagTextureLayer': 'a data file lays no texture layer and retextures nothing (drawing only)',
    'EEModScript_CivilizationTagRetexture': 'a data file lays no texture layer and retextures nothing (drawing only)',
    'EEModScript_TextureLayer': 'a data file lays no texture layer and retextures nothing (drawing only)',
    'EEModScript_Retexture': 'a data file lays no texture layer and retextures nothing (drawing only)',
    'EEModScript_GameIndex': 'a data file asks nothing of the game (ee.game)',
    'EEModScript_GameWritten': 'a data file asks nothing of the game (ee.game)',
    'EEModScript_CameraShape': 'a data file gives the camera no shape (drawing only)',
    'EEModScript_EditorActionsIndex': 'a data file has no handler (the editor\'s actions are named to one)',
    'EEModScript_EditorActionsWritten': 'a data file has no handler (the editor\'s actions are named to one)',
    'EEModScript_UIEditorControl': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIEditorKey': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIEditorPlace': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIEditorRow': 'a data file makes no screen (ee.ui)',
    'EEModScript_UIScrollCamera': 'a data file makes no screen (ee.ui)',
    'EEModUIEditorNumber': 'a data file makes no screen (ee.ui)',
    'EEModUIEditorString': 'a data file makes no screen (ee.ui)',
    'EEModUIEditorTab': 'a data file makes no screen (ee.ui)',
}


def reader_problems():
    """The model is the reader rule for rule: every refusal (luaL_error) of every function of EEModScript.cpp but those
    of NOT_MODELED has its words in a message of this file (each of the reader's %-values standing for any text), so
    a refusal the reader has and the model lacks is found offline -> the problems, [] when there are none"""
    import ast
    text = READER.read_text(encoding='latin-1')
    mine = [n.value for n in ast.walk(ast.parse(pathlib.Path(__file__).read_text(encoding='utf-8')))
            if isinstance(n, ast.Constant) and isinstance(n.value, str)]
    out, seen = [], set()
    for m in re.finditer(r'^[A-Za-z][^\n;(]*?\b(\w+)\([^;{]*?\)\s*\n?\{\n(.*?)^\}\n', text, re.M | re.S):
        name, body = m.group(1), m.group(2)
        seen.add(name)
        if name in NOT_MODELED:
            continue
        for e in re.finditer(r'luaL_error\(inState,\s*((?:"(?:[^"\\]|\\.)*"\s*)+)', body):
            words = re.sub(r'\\(.)', r'\1', ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', e.group(1))))
            parts = re.split(r'%[-0-9.]*l?[sdfgic]', words)
            if sum(len(p.strip(' :')) for p in parts) < 6:
                continue   # ("%s: %s": the table's own message, which the model's ModTable gives)
            rule = re.compile('.*?'.join(re.escape(p) for p in parts), re.S)
            if not any(rule.fullmatch(x) for x in mine):
                out.append('%s: %s refuses "%s", and the model has no such refusal' % (READER.name, name, words))
    for name in sorted(set(NOT_MODELED) - seen):
        out.append('%s: NOT_MODELED names %s, which it has not' % (READER.name, name))
    return out


def negative_cases(text, games):
    """The file broken in nine ways (each must be caught)"""
    s = text.decode('latin-1')
    cases = {}
    m = re.search(r'(\n    \w+ += )(\d+)(,\n)', s)
    cases['one number changed'] = s[:m.start(2)] + str(int(m.group(2)) + 1) + s[m.end(2):] if m else None
    m = re.search(r'\n    (\w+)( += )(?!.*based_on)', s)
    cases['one field name misspelled'] = s[:m.start(1)] + m.group(1) + 'x' + s[m.end(1):] if m else None
    m = re.search(r'\n    based_on += [^\n]*\n', s)
    cases['one based_on dropped'] = s[:m.start()] + '\n' + s[m.end():] if m else None
    m = re.search(r'\n\w+ "([^"\n]+)" \{\n(?!    based_on)', s)
    cases["a changed thing's name misspelled"] = s[:m.start(1)] + m.group(1) + 'x' + s[m.end(1):] if m else None
    m = re.search(r'\n[^\n]*:remove\(\)\n', s)
    cases['one removal dropped'] = s[:m.start()] + '\n' + s[m.end():] if m else None
    m = re.search(r'(= ee\.epochs\.)(\w+)', s)
    if m:
        other = 'bronze' if m.group(2) != 'bronze' else 'dark'
        cases['an epoch swapped'] = s[:m.start(2)] + other + s[m.end(2):]
    else:
        cases['an epoch swapped'] = None
    # (the reader's own refusals, which the proof meets only where the model has them: reader_problems)
    m = re.search(r'\n    \w*(?:string_id|name_id) += "([^"\n]+)"', s)
    cases["a string's key misspelled"] = s[:m.start(1)] + m.group(1) + 'x' + s[m.end(1):] if m else None
    cases['a string named by its id'] = None
    for m in re.finditer(r'\n    \w*(?:string_id|name_id) += ("([^"\n]+)")', s):
        sid = games.strings.find(m.group(2).encode('latin-1'))
        if sid >= 0 and not games.strings.is_new(sid):
            cases['a string named by its id'] = s[:m.start(1)] + str(sid) + s[m.end(1):]
            break
    m = re.search(r'\nunit ("[^"\n]+") \{\n(?:    [^\n]*\n)*?    roles += \{ "[^\n]*\n(?:    [^\n]*\n)*\}\n', s)
    probe = '%s probe' % mod_value('Id')
    cases["a copy given other roles than its unit type's"] = \
        s[:m.end()] + 'unit "%s" { based_on = %s, roles = {} }\n' % (probe, m.group(1)) + s[m.end():] if m else None
    return {k: (v.encode('latin-1') if v is not None else None) for k, v in cases.items()}


def check(out, files, negative=False):
    t0 = time.time()
    out = pathlib.Path(out)
    for p in (out / 'data.lua', out / 'mod.ini', report_path(out)):
        if not p.is_file():
            fail('%s is missing: run make first' % p)
    text = (out / 'data.lua').read_bytes()
    report = json.loads(report_path(out).read_text(encoding='utf-8'))
    declared = {(c[0], c[1], c[2]): c[3] for c in report['cells']}
    for key, reason in declared.items():
        if reason not in REASONS:
            fail('%s: the cell %s has no known reason (%s)' % (report_path(out), ' '.join(key), reason))
    problems = reader_problems()
    if problems:
        fail('the model is not the reader: ' + '; '.join(problems))
    games = Games(files)
    games.read_mod_strings(out)
    why = prove(games, text, declared)
    if why:
        fail('%s does not give the other game\'s tables: %s' % (out / 'data.lua', why))
    equal = sum(1 for name in games.tables if not any(k[0] == name for k in declared))
    print('data_mod check: %s applied to Empire Earth\'s tables gives Art of Conquest\'s, row by row and field by '
          'field: %d of %d tables whole, and for the rest all but the %d cells the report lists with their reasons '
          '(%.0f s)' % (out / 'data.lua', equal, len(games.tables), len(declared), time.time() - t0))
    # (the model reads the forms this tool writes: Lua itself must take the file too)
    luac, why = lua_compiler()
    if luac is None:
        print('data_mod check: %s is not compiled by Lua 5.4: %s' % (out / 'data.lua', why))
    else:
        import subprocess
        r = subprocess.run([str(luac), '-p', str(out / 'data.lua')], capture_output=True, text=True)
        if r.returncode:
            fail('Lua 5.4 refuses %s: %s' % (out / 'data.lua', (r.stdout + r.stderr).strip()[:300]))
        print('data_mod check: %s compiles in Lua 5.4 (%s)' % (out / 'data.lua', luac))
    if not negative:
        return 0
    bad = 0
    for what, broken in negative_cases(text, games).items():
        if broken is None:
            print('  %s: no place for it in the file' % what)
            continue
        result = prove(games, broken, declared)
        print('  %s: %s' % (what, result or 'NOT CAUGHT'))
        bad += result is None
    if bad:
        fail('%d broken files were not caught' % bad)
    return 0


# ---------------------------------------------------------------- the mod's other files

# The folders of Art of Conquest's data path whose files the mod's Data folder does not carry, and why (by the folder's
# name in lower case)
FILES_LEFT = {
    'db': "the tables: data.lua makes them of Empire Earth's (a table no kind is for is written as it is)",
    'saved games': "a player's own files, not the game's: there is one saved games folder",
}


DECLARED_FILES = ("the premade civilizations Empire Earth has not: data.lua declares them by their upgrades' names "
                  "(ee.add_civilization; Maker.declare_civilization)")


def declared_civilization_files(files):
    """The civilization files of Art of Conquest's premade civilizations that Empire Earth has not (lower case)"""
    names = {}
    for g in ('ee', 'aoc'):
        t = ModTable(PREMADE, load_spec(g), files[g][PREMADE])
        names[g] = {t.get(i, 'mFileName', 0)[1].lower() for i in range(len(t.rows))}
    return {n.decode('latin-1') + '.civ' for n in names['aoc'] - names['ee']}


def file_places(a):
    """The two games' data paths as places of tools/open_data.py (every file, by its lower-case name, as the game's
    path finds it: the loose folders first, then the archives) -> (Art of Conquest's, Empire Earth's, what they are)"""
    import open_data
    if not a.data and install_sources(a.game, a.base) is not None:
        import sources
        dirs = sources.game_dirs(a.game, a.base)
        places = open_data.places(a.game, a.base)[1]
        source = 'the installs'
        if getattr(a, 'aoc_data_order', False):
            # Stable by root: each install's loose files still beat its archive. The mod's own Data folder
            # takes precedence in the game. No change to mod priority or to a running peer's data path.
            places.sort(key=lambda p: (p.folder or p.archive.parent).parent != dirs[0])
            source = 'the installs (Art of Conquest first)'
        return places, open_data.places(dirs[1], dirs[1])[1], source
    d = data_dir(a.data)
    return ([open_data.Place('%s\\Data' % TREES['aoc'], folder=d / TREES['aoc'] / 'Data')],
            [open_data.Place('%s\\Data' % TREES['ee'], folder=d / TREES['ee'] / 'Data')], 'the binary trees in %s' % d)


def find_place(places_, name):
    for p in places_:
        if name in p.names:
            return p
    return None


def place_file(p, name):
    """The loose file of a place's name -> its path, None for an archive's"""
    return p.folder / p.names[name].replace('\\', os.sep) if p.folder is not None else None


def same_file(p, q, name):
    """Whether the two places hold the name with the same bytes"""
    f, g = place_file(p, name), place_file(q, name)
    if f is not None and g is not None:
        if f.resolve() == g.resolve():
            return True
        if f.stat().st_size != g.stat().st_size:
            return False
    return p.read(name) == q.read(name)


RMV_STRING = re.compile(rb'^(\s*StringTableID\s+)(\d+)', re.M)


def rmv_string_keys():
    """{id: key} of Art of Conquest's strings that the one exe has no string of (lang_strings.game_keys): the numbers
    a random map script may name that only a key can name under the mod"""
    import lang_strings
    _, base, aoc = lang_strings.game_strings()
    if aoc is None:
        return {}
    return {sid: key for sid, key in lang_strings.game_keys(aoc, 1).items() if sid not in base}


def put_script(p, name, target, keys):
    """A random map script whose StringTableID is a number of keys (a string only Art of Conquest's table has, which
    the one exe's has not: the mod's Strings file gives it a new id) written with the string's key in its place, as
    the game's reader of the scripts takes a key there (EERandomMap::Initialize) -> 'converted', or None for a script
    to lay in as it is"""
    data = p.read(name)
    m = RMV_STRING.search(data)
    if m is None or int(m.group(2)) not in keys:
        return None
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(data[:m.start(2)] + keys[int(m.group(2))].encode('ascii') + data[m.end(2):])
    return 'converted'


def put_file(p, name, target):
    """The place's file at target: a hard link of a loose file (a copy where the file system links none, or where
    the file is read-only, as a CD install's often are: a link would share the attribute, and a later make could not
    take it out), an archive's file written out -> 'linked', 'copied' or 'written'"""
    import shutil
    target.parent.mkdir(parents=True, exist_ok=True)
    f = place_file(p, name)
    if f is None:
        target.write_bytes(p.read(name))
        return 'written'
    if os.access(f, os.W_OK):
        try:
            os.link(f, target)
            return 'linked'
        except OSError:
            pass
    shutil.copy2(f, target)
    os.chmod(target, stat.S_IREAD | stat.S_IWRITE)
    return 'copied'


def remove_tree(path):
    """A folder an earlier make made taken out; a read-only file in it (a link whose file was made read-only since)
    is made writable first: that changes the attribute of the one file, the install's too"""
    import shutil

    def writable(func, f, info):
        os.chmod(f, stat.S_IREAD | stat.S_IWRITE)
        func(f)
    if path.exists():
        shutil.rmtree(path, onerror=writable)


def make_files(out, files, a):
    """The mod's files besides data.lua and mod.ini, made from the Art of Conquest install (or the trees) into the
    folder out:
      - Data\\Db\\<table>.dat for each table no kind is for (mod_kinds.CLOSED: dbcivpowers, which the mod's native
        module reads, ee/EEModTables.h), Art of Conquest's file as it is;
      - Strings\\<language>.txt, Art of Conquest's strings by key (tools/lang_strings.py --keyed): of the install's
        Language.dll, with the trees of the repository's Language.rc of Art of Conquest;
      - Data\\<the rest>: every file of Art of Conquest's data path that Empire Earth's has not, or has with other
        bytes (models, textures, sounds, maps, campaigns, the premade civilizations' .civ files, which the one
        reader EELoadCivilization reads in both games), but those of FILES_LEFT: a hard link of the loose file
        (a copy where none can be made, or of a read-only file), an archive's file written out. The game searches
        the mod's Data folder ahead of its own (EEModAddDataDirectories); a mod names no folder outside its own
        (ee.mod.use), so the files are in it. Then the mod's own files (OWN_DATA), which no install has. A random map script whose StringTableID is a number only Art of
        Conquest's string table has is written with that string's key in its place (put_script): the mod's Strings
        file gives such a string a new id, which only the key names. The Strings file gives the strings that Art of
        Conquest's texts and its native module ask for by number their own numbers (key #number = text,
        lang_strings.asked_by_number), where the one exe's table has none of that number.
      - Config\\<file>: the lines of Art of Conquest's lobby files (CONFIG_FILES: its product name and folder on the
        lobby's servers, its directory servers, its version) whose values are not Empire Earth's, as the game takes a
        mod's lines for its config files (EEModManager::PatchConfigText). Without them the lobby presents itself as
        Empire Earth while a mod gives it Art of Conquest's version, and the lobby's version server refuses it.
    A hard link is the install's file itself under a second name: whatever writes into the mod's Data folder or
    changes a file's attributes there (a stage's attrib -R, phase3's aocmod.sh) changes the install's file. The game
    only reads it, and nothing of the build writes there.
    What an earlier make put there is taken out first. -> what was made, for the report"""
    import lang_strings
    out = pathlib.Path(out).resolve()
    for d in ('Data', 'Strings', 'Config'):
        remove_tree(out / d)
    theirs, mine, source = file_places(a)
    declared = declared_civilization_files(files)
    import open_data
    dirs = open_data.canonical_dirs(theirs)
    made = []
    tables = {}
    db = dirs.get('db', 'Db')
    for stem in sorted(mod_kinds.CLOSED):
        data = files['aoc'].get(stem)
        if data is None:
            continue
        target = out / 'Data' / db / (stem + '.dat')
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        made.append(target.relative_to(out).as_posix())
        tables[stem] = {'bytes': len(data)}
    # (Art of Conquest's strings its texts and its native module ask for by number: written with their own numbers,
    # which the one exe's table has not, so that the number finds them; lang_strings.asked_by_number)
    numbered = lang_strings.asked_by_number()
    language = sources_dll(a)
    if language is not None and a.language not in (None, ENGLISH):
        # a translation: its strings in the install's language, over the repository's English text of Art of
        # Conquest's (the English file, which the game reads first, has every string the translation lacks)
        _, _, aoc = lang_strings.game_strings()
        strings_from = "%s (the install's language, %04x), over %s" % (
            language, a.language, lang_strings.AOC_RC.relative_to(ROOT).as_posix())
        written = [lang_strings.write_keyed_strings(ENGLISH, aoc, 'aoc', out, strings_from, numbered)]
        written += lang_strings.write_keyed(language, 'aoc', out, numbered, language=a.language)
    elif language is not None:
        written = lang_strings.write_keyed(language, 'aoc', out, numbered)   # (a file per language the dll has)
        strings_from = str(language)
    else:
        # (with the binary trees, which hold no Language.dll: a test's stand-in, not the install's strings that the
        # design's section 32.3 takes)
        rc_language, _, aoc = lang_strings.game_strings()
        strings_from = ("%s, the repository's text of Art of Conquest's strings, NOT an install's Language.dll (the "
                        "binary trees hold none: a test's stand-in)" % lang_strings.AOC_RC.relative_to(ROOT).as_posix())
        written = [lang_strings.write_keyed_strings(rc_language, aoc, 'aoc', out, strings_from, numbered)]
    made += [path.relative_to(out).as_posix() for path, _ in written]
    how = collections.Counter()
    by_folder = collections.defaultdict(collections.Counter)
    left = collections.Counter()
    script_keys = rmv_string_keys()
    names = sorted({n for p in theirs for n in p.names})
    import ee_progress
    for i, name in enumerate(names):
        ee_progress.files('compared', i + 1, len(names), name=name)
        top = name.split('\\')[0] if '\\' in name else ''
        p = find_place(theirs, name)
        q = find_place(mine, name)
        if q is not None and same_file(p, q, name):
            continue
        if top in FILES_LEFT:
            left[top] += 1
            continue
        if top == 'civilizations' and name.split('\\')[-1] in declared:
            left['declared civilizations'] += 1
            continue
        target = out / 'Data' / open_data.spell(p.names[name], dirs).replace('\\', os.sep)
        kind = put_script(p, name, target, script_keys) if name.lower().endswith('.rmv') else None
        kind = kind or put_file(p, name, target)
        how[kind] += 1
        by_folder[dirs.get(top, top)]['new' if q is None else 'changed'] += 1
        by_folder[dirs.get(top, top)]['bytes'] += target.stat().st_size
        made.append(target.relative_to(out).as_posix())
    # (the mod's own files last: one of them takes the place of an install's file of the same name)
    if OWN_DATA.is_dir():
        for p in sorted(OWN_DATA.rglob('*')):
            if not p.is_file():
                continue
            parts = p.relative_to(OWN_DATA).parts
            target = out / 'Data' / dirs.get(parts[0].lower(), parts[0])
            target = target.joinpath(*parts[1:])
            target.parent.mkdir(parents=True, exist_ok=True)
            if target.exists():
                target.unlink()   # (a hard link to the install's file is replaced, never written through)
            shutil.copyfile(p, target)
            how['own'] += 1
            made.append(target.relative_to(out).as_posix())
    made += make_config(out, a)
    print('data_mod: %s: %d of Art of Conquest\'s files besides its tables (%s), %d table(s) no kind is for, '
          'strings by key %s (%s)' % (out, sum(how.values()), ', '.join('%s %d' % x for x in sorted(how.items())),
                                       len(tables), ', '.join('%s %d' % (path.name, count) for path, count in written),
                                       strings_from))
    return {'from': source, 'tables': tables,
            'strings': {'files': {path.relative_to(out).as_posix(): count for path, count in written},
                        'from': strings_from},
            'data': {'how': dict(how), 'by_folder': {k: dict(v) for k, v in sorted(by_folder.items())},
                     'left_out': {k: {'files': left[k], 'why': FILES_LEFT.get(k, DECLARED_FILES)}
                                  for k in sorted(left)}},
            'made': made}


# The lobby's files of an install whose lines a mod may change (its Config\<file>, EEModManager::PatchConfigText)
CONFIG_FILES = ('WONLobby.cfg', 'zzWONVersion.cfg')


def config_roots(a):
    """The folders that hold the two games' lobby files (CONFIG_FILES) -> (Art of Conquest's, Empire Earth's)"""
    if not a.data and install_sources(a.game, a.base) is not None:
        import sources
        dirs = sources.game_dirs(a.game, a.base)
        return dirs[0], dirs[1]
    d = data_dir(a.data)
    return d / TREES['aoc'], d / TREES['ee']


def config_values(path):
    """A lobby file's top-level "Key: value" lines, keys read as EEModConfigKey reads them -> {key in lower case:
    (its value without a // comment, the line)}; {} when there is no file"""
    try:
        text = path.read_bytes().decode('latin-1')
    except OSError:
        return {}
    out = {}
    for line in text.split('\n'):
        line = line.rstrip('\r')
        s = line.lstrip(' \t')
        if not s or s.startswith('//') or ':' not in s:
            continue
        key = s[:s.index(':')].rstrip(' \t')
        if not key or any(c in key for c in ' \t{}'):
            continue
        out.setdefault(key.lower(), (s[s.index(':') + 1:].split('//')[0].strip(), line))
    return out


def make_config(out, a):
    """OUT/Config/<file> for each lobby file (CONFIG_FILES): Art of Conquest's lines whose values are not Empire
    Earth's (make_files) -> the files made"""
    aoc, base = config_roots(a)
    made = []
    for name in CONFIG_FILES:
        theirs, mine = config_values(aoc / name), config_values(base / name)
        lines = [line for key, (value, line) in theirs.items() if mine.get(key, (None,))[0] != value]
        if not lines:
            continue
        target = out / 'Config' / name
        target.parent.mkdir(parents=True, exist_ok=True)
        head = "// Art of Conquest: its lines of the game's %s that are not Empire Earth's (tools/data_mod.py)" % name
        target.write_bytes(''.join(x + '\r\n' for x in [head] + lines).encode('latin-1'))
        made.append(target.relative_to(out).as_posix())
    return made


def sources_dll(a):
    """The Art of Conquest install's Language.dll, None with the trees (or an install without one)"""
    if a.data or install_sources(a.game, a.base) is None:
        return None
    import sources
    dll = sources.game_dirs(a.game, a.base)[0] / 'Language.dll'
    return dll if dll.is_file() else None


def files_signature(a):
    """What make_files reads, as a hash of the name, size and time of every file below the data paths' folders, and of
    the Language.dll it reads: what a made mod's files are made from"""
    import hashlib
    h = hashlib.sha256()
    if not a.data and install_sources(a.game, a.base) is not None:
        import sources
        dirs = sources.game_dirs(a.game, a.base)
        roots = [d / 'Data' for d in dirs]
    else:
        d = data_dir(a.data)
        roots = [d / TREES['aoc'] / 'Data', d / TREES['ee'] / 'Data']
    paths = []
    for root in roots:
        for dirpath, _, filenames in os.walk(root):
            paths += [pathlib.Path(dirpath) / f for f in filenames]
    paths += [f for root in config_roots(a) for f in (root / n for n in CONFIG_FILES) if f.is_file()]
    dll = sources_dll(a)
    for f in sorted(paths) + ([dll] if dll is not None else []):
        st = f.stat()
        h.update(('%s\0%d\0%d\0' % (f, st.st_size, st.st_mtime_ns)).encode('utf-8', 'surrogateescape'))
    h.update(('language %s\0' % (a.language,)).encode('ascii'))   # (the Strings files are made in it)
    return h.hexdigest()


def lua_compiler():
    """luac of the vendored Lua 5.4 (the one the game runs a mod's file in), built once from src/ThirdParty/lua into
    build/tools/luac with the build's clang-cl (elsewhere: cc) -> (its path, None), or (None, why not)"""
    import shutil
    import subprocess
    sources = sorted(p for p in LUA_SOURCE.glob('*.c') if p.name != 'lua.c')
    exe = LUAC_DIR / ('luac.exe' if os.name == 'nt' else 'luac')
    if exe.is_file() and exe.stat().st_mtime >= max(p.stat().st_mtime for p in LUA_SOURCE.iterdir()):
        return exe, None
    LUAC_DIR.mkdir(parents=True, exist_ok=True)
    if os.name != 'nt':
        cc = shutil.which('cc')
        if cc is None:
            return None, 'no cc to build its luac with'
        r = subprocess.run([cc, '-O1', '-w', '-o', str(exe), *map(str, sources), '-lm'], capture_output=True, text=True)
        return (exe, None) if r.returncode == 0 else (None, 'its luac does not build: ' + r.stderr.strip()[:200])
    try:
        msvc, sdk, _, _ = ee.modern_dirs()
        libs = ee.lib_paths()
    except SystemExit as e:
        return None, str(e)
    include = ';'.join(str(d) for d in (msvc / 'include', sdk / 'ucrt', sdk / 'um', sdk / 'shared'))
    objs = []
    for p in sources:
        obj = LUAC_DIR / (p.stem + '.obj')
        r = subprocess.run([str(ee.CLANG), '/nologo', '/c', '/O1', '/MT', '/w', '/Fo' + str(obj), str(p)],
                           env=dict(os.environ, INCLUDE=include), capture_output=True, text=True)
        if r.returncode:
            return None, 'its luac does not build: %s' % (r.stdout + r.stderr).strip()[:200]
        objs.append(str(obj))
    r = subprocess.run([str(ee.LLD_LINK), '/nologo', '/OUT:' + str(exe), '/SUBSYSTEM:CONSOLE', *objs, *libs,
                        *ee.RUNTIME_LIBS], capture_output=True, text=True)
    if r.returncode:
        return None, 'its luac does not link: %s' % (r.stdout + r.stderr).strip()[:200]
    return exe, None


def inputs_hash(files, a):
    """What a made mod is made from, as one hash: both games' tables, the install's strings, this tool and the files
    it reads its rules from, the roles' rules (tools/unit_roles.py: from the game's sources), and what its other files
    are made from (files_signature)"""
    import hashlib
    import lang_strings
    import unit_roles
    h = hashlib.sha256()
    h.update(files_signature(a).encode('ascii'))
    h.update((HERE / 'open_data.py').read_bytes())
    for g in ('ee', 'aoc'):
        for stem in sorted(files[g]):
            h.update(b'%s/%s/%d\0' % (g.encode(), stem.encode('latin-1'), len(files[g][stem])))
            h.update(files[g][stem])
    h.update(files.get('language', b''))
    for p in (HERE / 'data_mod.py', HERE / 'mod_kinds.py', HERE / 'eedata' / 'binfmt.py', SPECS['ee'], SPECS['aoc'],
              HERE / 'unit_roles.py', HERE / 'unit_roles.json', HERE / 'lang_strings.py', mod_kinds.SCRIPT,
              STRING_IDS, TECH_IDS, lang_strings.RC, lang_strings.AOC_RC, MOD['ini']):
        h.update(p.read_bytes() if p.is_file() else b'')
    games = {g: unit_roles.Game(g) for g in ('ee', 'aoc')}
    roles = unit_roles.Roles(games)
    h.update(json.dumps([list(roles.names), list(roles.ids), {g: [roles.rule(g, i) for i in roles.ids] for g in games},
                         {g: sorted(games[g].constants.items()) for g in games}, games['aoc'].category_classes],
                        default=str, sort_keys=True).encode('utf-8'))
    return h.hexdigest()


def build_step(out, game_dir=None, base_dir=None):
    """The build's step (tools/build.py, tools/xbuild.py, for Empire Earth's exe): the Art of Conquest mod made into
    <out>/mods/Art of Conquest and proven, when the installs (or $EE_OPEN_DATA's trees) are there, and kept when what
    it is made from (inputs_hash) is what the last made one was made from; else a line that says why not, and what an
    earlier build made there is taken out"""
    a = argparse.Namespace(data=None, game=game_dir, base=base_dir, language=None)   # (the build: the dll's own)
    folder = pathlib.Path(out) / 'mods' / MOD['folder']
    if install_sources(game_dir, base_dir) is None and data_dir() is None:
        # (what this tool made: its data.lua, its report, and the mod.ini it copied in when the folder has nothing
        # else left; the native module's files stay)
        made = (folder / 'data.lua').is_file()
        if made:
            (folder / 'data.lua').unlink()
            report_path(folder).unlink(missing_ok=True)
            for d in ('Data', 'Strings', 'Config'):
                remove_tree(folder / d)
            if [f.name for f in folder.iterdir()] == ['mod.ini']:
                (folder / 'mod.ini').unlink()
            if not any(folder.iterdir()):
                folder.rmdir()
        print('data_mod: no Art of Conquest install (nor the binary trees of $EE_OPEN_DATA or build/open_data): its '
              'mod is not made' + (' (the one an earlier build made in %s is taken out)' % folder if made else ''))
        return 0
    files, source = read_tables(a)
    inputs = inputs_hash(files, a)
    try:
        report = json.loads(report_path(folder).read_text(encoding='utf-8'))
        kept = report.get('inputs') == inputs and 'files' in report and \
            all((folder / f).is_file() for f in report['files']['made'])
    except (OSError, ValueError):
        kept = False
    if kept and (folder / 'data.lua').is_file() and (folder / 'mod.ini').is_file():
        print('data_mod: %s is made from these tables and files by this tool already (proven then): kept' % folder)
        return 0
    # (the mod's Strings file first: the file's strings are named by the keys it gives)
    made = make_files(folder, files, a)
    make(folder, files, source)
    check(folder, files)
    # (the hash only once the mod is proven: a mod that failed is made again)
    report = json.loads(report_path(folder).read_text(encoding='utf-8'))
    report['files'] = made
    report['inputs'] = inputs
    report_path(folder).write_text(json.dumps(report, indent=1) + '\n', encoding='utf-8')
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('command', choices=['make', 'check'])
    ap.add_argument('out', help='the mod folder')
    ap.add_argument('--data', help='the binary trees (tools/open_data.py) instead of the installs')
    ap.add_argument('--game', help="Art of Conquest's install")
    ap.add_argument('--base', help="Empire Earth's install")
    ap.add_argument('--language', type=lambda s: int(s, 16), metavar='ID',
                    help="the installs' language (a Windows language id in hex: 0419; default the Language.dll's own)")
    ap.add_argument('--aoc-data-order', action='store_true',
                    help="make from both installs, preferring Art of Conquest's archive to base loose files")
    ap.add_argument('--negative', action='store_true', help='check: also break the file nine ways')
    a = ap.parse_args()
    if a.aoc_data_order and (a.command != 'make' or a.data or install_sources(a.game, a.base) is None):
        ap.error('--aoc-data-order needs make with both installs, before their files are merged')
    out = pathlib.Path(a.out).resolve()
    if out.is_relative_to(ROOT) and not out.is_relative_to(ROOT / 'build'):
        fail('%s is inside the repository: what is made from the installs goes under build/ or outside it' % out)
    import ee_progress
    ee_progress.stage("Reading both games' tables")
    files, source = read_tables(a)
    if a.command == 'make':
        made = make_files(out, files, a)
        ee_progress.stage("Writing Art of Conquest's changes to the tables")
        make(out, files, source)
        report = json.loads(report_path(out).read_text(encoding='utf-8'))
        report['files'] = made
        report_path(out).write_text(json.dumps(report, indent=1) + '\n', encoding='utf-8')
        return 0
    return check(out, files, a.negative)


if __name__ == '__main__':
    sys.exit(main())
