"""Exercise the main-game diplomacy control's original virtual dispatch without a game."""
from pathlib import Path
import json
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import override_entry

unit = 'Empire Earth/UI Events/EEUIEMainGameEvents.cpp'
events = (ROOT / 'src' / unit).read_text(encoding='latin1')
manager = (ROOT / 'src/Empire Earth/User Interface Thread/EEUIManager.cpp').read_text(encoding='latin1')
assert 'RegisterControlEventCallback(EECreateMainGameEvent)' in manager
assert 'case kControlEventSRMMainGameDiplomacy:\n        theEvent = new EEUIEMGDisplayDiplomacy;' in manager
start = events.index('EE_OVERRIDABLE(presentation)\nlong EEUIEMGDisplayDiplomacy::ProcessEvent(')
handler = events[start:events.index('\n}', start) + 2]
with tempfile.TemporaryDirectory() as tmp:
    source = Path(tmp) / 'button.cpp'
    source.write_text('''
#include <cassert>
#include "ee/EEModOverride.h"
struct UIForm {} form;
struct UIEntity {};
struct UIEvent { virtual long ProcessEvent(UIForm*, UIEntity*) = 0; };
struct EEUIEMGDisplayDiplomacy : UIEvent { long ProcessEvent(UIForm*, UIEntity*) override; };
constexpr int kFormDiplomacy = 27, kErrorOK = 0;
struct World { bool active; bool GetCurrentPlayer() { return active; } } gWorld;
struct Manager {
    UIForm* GetFormByID(int id) { assert(id == kFormDiplomacy); return &form; }
} manager, *gUIManager = &manager;
struct UI {
    int opens;
    void SwitchToForm(UIForm* next) { assert(next == &form); ++opens; }
} ui, *gUserInterface = &ui;
''' + handler + '''
int main() {
    EEUIEMGDisplayDiplomacy button;
    UIEvent* event = &button;
    assert(event->ProcessEvent(nullptr, nullptr) == kErrorOK && !ui.opens);
    gWorld.active = true;
    assert(event->ProcessEvent(nullptr, nullptr) == kErrorOK && ui.opens == 1);
}
''')
    ir = subprocess.check_output(['clang++', '-std=c++17', '-I', ROOT / 'include', '-S', '-emit-llvm',
                                  source, '-o', '-'], text=True)
    result, entries = override_entry.rewrite(ir, source.read_text(), source.name)
    entry, = entries
    assert entry['kind'] == 'presentation' and entry['signature'] == 'i64 (ptr, ptr, ptr)'
    assert all(entry['name'] + suffix in result for suffix in ('$slot', '$base'))
    ll = source.with_suffix('.ll')
    ll.write_text(result)
    subprocess.run(['clang++', ll, '-o', source.with_suffix('')], check=True)
    subprocess.run([source.with_suffix('')], check=True)
    print('PASS diplomacy button factory, presentation slot and stock form selection', entry)

if '--check-target' in sys.argv:
    game = ROOT / 'build/xbuild/macos-arm64/game'
    marks = json.loads((game / 'overridable.json').read_text())
    assert [m for m in marks if m['name'] == entry['name']] == [dict(entry, unit=unit)]
    exports = subprocess.check_output(['nm', '-gUj', game / 'empire-earth'], text=True).splitlines()
    assert all('_' + entry['name'] + suffix in exports for suffix in ('', '$slot', '$base'))
    print('PASS paired host exports')
