"""Check the arm64 host and AoC against the unmodified 7ee247d5 interface."""
from hashlib import sha256
import json
from pathlib import Path
import re
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
import override_texts

GAME = Path(__file__).resolve().parents[2] / 'build/xbuild/macos-arm64/game'
HOST = GAME / 'empire-earth'
AOC = GAME / 'native/Mod/aoc.dylib'
# Each added definition must be reachable from a real caller in the linked build.
VISIBILITY = '_ZN26EECPIntelligencePlayerFile9CountUnitEP16EEComputerPlayerP6EEUnitb'
EXIT = '_Z23EEExitAfterConfirmationv'
CREDIT = '_ZN8EEPlayer10CreditKillEP6EEUnitl'
SORT = '_Z21EESortEscapeAttackersP13EEComplexUnitRNSt3__16vectorIP6EEUnitNS1_9allocatorIS4_EEEE'
TAGS = '_Z20EEGetDamageTagPointsP15EEGraphicObjectml'
ADDED = {
    VISIBILITY: ('ai', 'i1 (ptr, ptr, ptr, i1)', 'AI Thread/EECPIntelligence.cpp'),
    EXIT: ('simulation', 'void ()', 'UI Events/EEUIEMainGameOptionsEvents.cpp'),
    CREDIT: ('simulation', 'void (ptr, ptr, i64)', 'Player/EEPlayer.cpp'),
    SORT: ('ai', 'void (ptr, ptr)', 'User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp'),
    TAGS: ('presentation', 'ptr (ptr, i64, i64)', 'Data Pre-Loading Thread/EEGraphicObject.cpp'),
}
EXTENSIONS = {
    '_Z16EEGetCameraRangel':
        ('presentation', 'float (i64)', 'Empire Earth/EECameraControl.cpp'),
    '_ZN15EEUIEGrabScroll12ProcessEventEP6UIFormP8UIEntity':
        ('presentation', 'i64 (ptr, ptr, ptr)', 'UI Events/EEUIEScrollZoomEvents.cpp'),
    '_ZN19EEUIEKeyboardScroll12ProcessEventEP6UIFormP8UIEntity':
        ('presentation', 'i64 (ptr, ptr, ptr)', 'UI Events/EEUIEScrollZoomEvents.cpp'),
    '_ZN15EEUIEHotKeyZoom12ProcessEventEP6UIFormP8UIEntity':
        ('presentation', 'i64 (ptr, ptr, ptr)', 'UI Events/EEUIEScrollZoomEvents.cpp'),
    '_Z14EEPruneSummaryP6UGraph':
        ('presentation', 'void (ptr)', 'UI Events/EEUIEPostGameSummaryEvents.cpp'),
    '_Z16EECombineSummaryP6UGraphPKS_S0_':
        ('presentation', 'void (ptr, ptr, ptr)', 'UI Events/EEUIEPostGameSummaryEvents.cpp'),
    '_ZN14EEUIEWheelZoom12ProcessEventEP6UIFormP8UIEntity':
        ('presentation', 'i64 (ptr, ptr, ptr)', 'UI Events/EEUIEWheelZoom.cpp'),
    '_ZN23EEUIEMGDisplayDiplomacy12ProcessEventEP6UIFormP8UIEntity':
        ('presentation', 'i64 (ptr, ptr, ptr)', 'UI Events/EEUIEMainGameEvents.cpp'),
    '_Z18EECreateEditorFormP9UIManager':
        ('presentation', 'ptr (ptr)', 'User Interface Thread/EEUIManager.cpp'),
    '_Z20EEAppendSummaryPointP12UGraphSeriesRK8U2DPointIlE':
        ('presentation', 'void (ptr, ptr)', 'User Interface Thread/EEUIPGSLineGraph.cpp'),
    '_Z14EEResizeEditorP15EEUserInterfacemm':
        ('presentation', 'void (ptr, i64, i64)', 'User Interface Thread/EEUserInterface.cpp'),
    '_ZN11EERandomMap10InitializeERK10FSFileSpec':
        ('simulation', 'i64 (ptr)', 'Random Map/EERandomMap.cpp'),
}
NEW_GLOBALS = {
    '_Z14EEPruneSummaryP6UGraph',
    '_Z14EEResizeEditorP15EEUserInterfacemm',
    '_Z16EECombineSummaryP6UGraphPKS_S0_',
    '_Z16EEGetCameraRangel',
    '_Z18EECreateEditorFormP9UIManager',
    '_Z20EEAppendSummaryPointP12UGraphSeriesRK8U2DPointIlE',
}


# The two pre-existing PlaceUnit and DeleteUnit entries remain part of the
# old ordered control. Only new marks may contribute slots here.
MODULE_ENTRIES = {
    '_ZN15EEGraphicObject17AcquireMediaModelERK12EEMediaModel':
        ('presentation', 'ptr (ptr, ptr)', 'Empire Earth/Data Pre-Loading Thread/EEGraphicObject.cpp'),
    '_ZN15EEEffectManager6UpdateEv':
        ('simulation', 'void (ptr)', 'Empire Earth/Graphics Thread/EEEffectManager.cpp'),
    '_Z21EEAirplaneCrashEffectP15EEEffectManagerP6EEUnitP15EEGraphicEffect':
        ('simulation', 'i64 (ptr, ptr, ptr)', 'Empire Earth/Physics Thread/EEPMAirplane.cpp'),
    '_Z21EEAirplaneCrashSplashP15EEEffectManagerR9GE3DPointP15EEGraphicEffect':
        ('simulation', 'i64 (ptr, ptr, ptr)', 'Empire Earth/Physics Thread/EEPMAirplane.cpp'),
    '_Z23EEHelicopterCrashEffectP15EEEffectManagerP6EEUnitP15EEGraphicEffect':
        ('simulation', 'i64 (ptr, ptr, ptr)', 'Empire Earth/Physics Thread/EEPMHelicopter.cpp'),
    '_Z23EEHelicopterCrashSplashP15EEEffectManagerR9GE3DPointP15EEGraphicEffect':
        ('simulation', 'i64 (ptr, ptr, ptr)', 'Empire Earth/Physics Thread/EEPMHelicopter.cpp'),
    '_Z23EECreateUnitDeathEffectP15EEEffectManagerP6EEUnitP15EEGraphicEffect':
        ('simulation', 'void (ptr, ptr, ptr)', 'Empire Earth/Units/EEUnit.cpp'),
}
PASS_UI = {
    'EEDrawChatName', 'EEE2DParticle::DrawPass6', 'EEE3DDisease::DrawPass5', 'EEE3DHurricane::DrawPass6',
    'EEE3DParticle::DrawPass6', 'EEE3DRain::DrawPass6', 'EEE3DSnow::DrawPass6', 'EEE3DVirus::DrawPass5',
    'EEE3DWaterSplash::DrawPass6', 'EEModGetText', 'EERenderObject::PickFrameUnit',
    'EERenderObject::PickFrameUnits', 'EERenderObject::PrepareFrameTerrain', 'EESaveDonePop',
    'EEUIManager::DisplayMessage', 'GEModel::PrepareTransforms',
}
PASS_SIM = {
    'EEUseGiganticPathSectors',
    'EECanHeal', 'EEComplexUnit::IsPassableBy', 'EEFindMissileLocation', 'EEFindShotLocation',
    'EEGroupMarkerLimitReached', 'EEMStartLoading::Execute', 'EEPhysics::RunSimulationTick',
    'EEPlayer::IsAlliedWith', 'EESeedGameRandom', 'EEUCGate::AreEnemiesNear', 'EEUCGate::IsPasserNear',
    'EEUGHealUnit::Work', 'EEWorld::AddTeam', 'EEWorld::CheckGameOver', 'EEWorld::RebuildTeams',
    'EEWorld::SetDiplomaticStance', 'NEWaitForSendTick', 'RTSWaitForTimerTick',
}
PASS_AI = {
    'EECPUnitManager::BalanceProduction',
}
PASS_GLOBALS = {
    'EEUseGiganticPathSectors',
    'EEDrawChatName', 'EEFindMissileLocation', 'EEFindShotLocation', 'EEGroupMarkerLimitReached',
    'EEPhysics::RunSimulationTick', 'EERenderObject::PickFrameUnit', 'EERenderObject::PickFrameUnits',
    'EERenderObject::PrepareFrameTerrain', 'EESaveDonePop', 'EESeedGameRandom', 'NEWaitForSendTick',
    'RTSWaitForTimerTick',
}
CONTROL_UI = {
    'EEReleaseSceneEffects',
    'EEAllowCameraRotation', 'EEApplyQuakeCamera', 'EECameraEyeHeight', 'EECameraGroundZ',
    'EECanShowCommands', 'EECursorGroundZ', 'EEEditorOpeningMode', 'EEFreeCameraTurn',
    'EERenderObject::FillGhostRecord', 'EERenderObject::PrepareRecordPools', 'EEUICUnitIconBar::DrawTextA',
    'EEUICUnitIconBar::Update', 'EEUIEDisableMouseMove::ProcessEvent', 'EEUIEMSEMultiPlayer::ProcessEvent',
    'EEUIEReturnToHomeRotation::ProcessEvent', 'EEUIERotateCamera::ProcessEvent',
    'EEUIESPELearningScenarios::ProcessEvent', 'EEUIESPELoadGame::ProcessEvent',
    'EEUIESPERandomMap::ProcessEvent', 'EEUIFMGStatusButton::DrawTextA',
    'EEUIFScenarioEditor::DrawBackground', 'EEUseFreeCameraFloor', 'EEUseFreeCameraRange',
    'EEUserInterface::ResizeGameScreen', 'RTSFrameIdleDelay', 'UIEditBox::UpdateKeyboard', 'UIManager::Pop',
    'UIManager::PopTo', 'UIManager::Push', 'UIManager::SwapForm',
}
CONTROL_SIM = {
    'EEClient::ProcessLocalUserInput', 'EECliffTileTexture', 'EEComputerPlayerLeaving', 'EEComputerSlotColor',
    'EEDiscardOrderSelection', 'EEEditorColorSet', 'EEEditorWaterColorSet', 'EEHerd::Update', 'EELoadCliffs',
    'EELoadTileTexture', 'EEMAddAndRemoveUnitsFromSelectedGroup::Execute',
    'EEMAddUnitsToSelectedGroup::Execute', 'EEMSelectUnits::Execute', 'EEMUnselectAllUnits::Execute',
    'EEMap::UpdateCliffs', 'EEPlaceWallLink', 'EERemoveCliffTile', 'EESEUICCommandUnits::MouseMove',
    'EESEUICCommandUnits::MouseRButtonUp', 'EESelectClickedUnit', 'EEServer::ProcessLocalUserInput',
    'EEUICUnitIconBar::MouseLButtonUp', 'EEUICUnitIconBar::MouseRButtonUp', 'EEUIFScenarioEditor::Open',
    'RTSMap::Raise',
}
PRESENTATION = {
    'SEConductor::SetMusicFolder', 'SEMixer::PlayChannel', 'SEMixer::SetChannelSample', 'SEMixer::SetSampleVolume',
    'SESoundManager::Play', 'SESoundManager::PlayAndReturnReferencedNode', 'SESoundManager::SetMaxChannels',
    'EEGraphics::RenderTo', 'EERenderObject::WalkVisibleTiles',
}
SIMULATION = {
    'EEParseCommandLine', 'EELoadGameFromCommandLine', 'WriteSaveGame', 'EEGameStateLoader::Load',
    'EELoadGameStateMemory', 'EEPlayer::ExecuteLocalSelection', 'EEMSelectUnits::PackUnits',
    'EEMap::PaintTerrainRect', 'EEMap::PaintEditorColors', 'EEInstallTerrainPalette', 'EEEditorCanPlant',
    'EEPreviewEditorPlacement', 'LoadSavedGameFile', 'EEAUndo::Virtual4', 'EEARedo::Virtual4',
    *('EESEA' + action + '::Virtual4' for action in (
        'CreateBlankMap', 'CreateRandomMap', 'MoveUnit', 'PaintArea', 'PaintElevation',
        'PaintMoutains', 'PaintTerrain', 'PlaceGate', 'PlaceWall', 'RotateUnits')),
}
EVENT_GLOBALS = {
    'EEMSelectUnits::PackUnits', 'EEPlayer::ExecuteLocalSelection', 'EELoadGameStateMemory',
    'EEMap::PaintEditorColors', 'EEInstallTerrainPalette', 'EEEditorCanPlant', 'EEPreviewEditorPlacement',
    'EERenderObject::WalkVisibleTiles', 'SEMixer::PlayChannel', 'SEMixer::SetChannelSample', 'SEMixer::SetSampleVolume',
}


def digest(names):
    return sha256(''.join(name + '\n' for name in sorted(names)).encode()).hexdigest()


def symbols(binary, flags):
    return set(subprocess.check_output(['nm', flags, binary], text=True).splitlines())


def check():
    for binary in HOST, AOC:
        assert subprocess.check_output(['lipo', '-archs', binary], text=True).strip() == 'arm64'
    marks = json.loads((GAME / 'overridable.json').read_text())
    assert sha256((GAME / 'overridable.json').read_bytes()).hexdigest() == (
        '610f6d362bab47befd1d906940a73b8e39a301b2a4d11a0297e34e51b02c8fe9')
    override_texts.use_itanium()
    names = {m['name']: override_texts.demangled(m['name']) for m in marks}
    module = [m for m in marks if m['name'] in MODULE_ENTRIES]
    assert len(module) == 7 and len(marks) == 667
    assert {m['name']: (m['kind'], m['signature'], m['unit']) for m in module} == MODULE_ENTRIES
    prior_marks = [m for m in marks if m not in module]
    assert sha256((json.dumps(prior_marks, indent=1) + '\n').encode()).hexdigest() == (
        '2a0766567d865830c218837ca1531f5da2a35d9361de338a43d62f0c8c7fec22')
    passes = [m for m in prior_marks if names[m['name']] in PASS_UI | PASS_SIM | PASS_AI]
    assert len(passes) == 36 and len(prior_marks) == 660
    for kind, expected in [('presentation', PASS_UI), ('simulation', PASS_SIM), ('ai', PASS_AI)]:
        assert {names[m['name']] for m in passes if m['kind'] == kind} == expected
    previous_controls = [m for m in prior_marks if m not in passes]
    assert sha256((json.dumps(previous_controls, indent=1) + '\n').encode()).hexdigest() == (
        '80c6b9aa6c3c14ef5d249fae409e6f4665f88b135aec7fcddbc15d3cf16ae7b1')
    controls = [m for m in previous_controls if names[m['name']] in CONTROL_UI | CONTROL_SIM]
    assert len(controls) == 56 and len(previous_controls) == 624
    for kind, expected in [('presentation', CONTROL_UI), ('simulation', CONTROL_SIM)]:
        assert {names[m['name']] for m in controls if m['kind'] == kind} == expected
    before = [m for m in previous_controls if m not in controls]
    assert sha256((json.dumps(before, indent=1) + '\n').encode()).hexdigest() == (
        'de42c7c66e288f3c7edd064a1a22b0731651a03884f95c9dfd6b63469ddf6b92')
    events = [m for m in before if names[m['name']] in PRESENTATION | SIMULATION]
    assert len(events) == 34 and len(before) == 568
    for kind, expected in [('presentation', PRESENTATION), ('simulation', SIMULATION)]:
        found = {names[m['name']] for m in events if m['kind'] == kind}
        assert found == expected, found ^ expected
    previous = [m for m in before if m not in events]
    assert sha256((json.dumps(previous, indent=1) + '\n').encode()).hexdigest() == (
        'dc88d43c606ad4ba71aa3c0e604c21a7adf3a2498a21f9b268a6e8328fdb3b1f')
    prior = [m for m in previous if m['name'] not in EXTENSIONS]
    assert len(prior) == 522 and len(previous) == 522 + len(EXTENSIONS)
    assert sha256((json.dumps(prior, indent=1) + '\n').encode()).hexdigest() == (
        '08f460d7d9a47ecad91ee61a21dd27cc883fdc6a05e7810374ff5a729e8eddbe')
    baseline = [m for m in prior if m['name'] not in ADDED]
    assert len(baseline) == 517 and len(prior) == 517 + len(ADDED)
    assert sha256((json.dumps(baseline, indent=1) + '\n').encode()).hexdigest() == (
        'b83ae01c45b67e4cd1994e67cf86f6db2e1637680eafe6336ab657c813e749b8')
    exports = symbols(HOST, '-gUj')
    assert digest(exports) == '1049c5a1411c3c9adaf886438844de49577a6b862bc2a48e46c3636eb0ac5fe6'
    module_exports = {'_' + name + suffix for name in MODULE_ENTRIES for suffix in ('$base', '$slot')}
    module_exports.update('_' + name for name in MODULE_ENTRIES if names[name] != 'EEEffectManager::Update')
    module_exports.update({
        '__ZN14GEModelManager12AcquireModelERK7UStringRNSt3__13mapImlNS3_4lessImEENS3_9allocatorINS3_4pairIKmlEEEEEEPFbP7GEModelPvESG_',
        '__ZN14GEModelManager17LoadModelInternalERK7UStringRNSt3__13mapImlNS3_4lessImEENS3_9allocatorINS3_4pairIKmlEEEEEEbPFbP7GEModelPvESG_',
    })
    assert module_exports <= exports and {'_' + name for name in MODULE_ENTRIES} <= exports
    exports -= module_exports
    assert digest(exports) == 'e3405076bdba787d7cfb2ccc26ed0a18b723f55ff5e29e1f33fd67a4eeeeaff4'
    display = '__Z31EEFindDisplayedGameOptionChoice18EEGameOptionChoicelRm'
    for lobby in ('UI_Events__EEUIELobbyEvents', 'WONAPI__WONLobby__GameCode__EmpireEarth__EELobbyMisc'):
        assert display in symbols(GAME / 'obj' / ('Empire_Earth__' + lobby + '.cpp.o'), '-uj')
    exports.remove(display)
    assert digest(exports) == '0f45ec02b171655d3c32d8168b6ded64e1e2b37ca5de6055bc9e007e678bbebc'
    new_names = {'_' + e['name'] for e in passes if names[e['name']] in PASS_GLOBALS}
    pass_exports = new_names | {'_' + e['name'] + suffix for e in passes for suffix in ('$base', '$slot')}
    assert {'_' + e['name'] for e in passes} | pass_exports <= exports
    exports -= pass_exports
    assert digest(exports) == '965eb3d3b16d847c6c36f467343e46df61cd0d9f0925c3166690fd2abbe6ad70'
    new_methods = {'EEClient::ProcessLocalUserInput', 'EEServer::ProcessLocalUserInput',
                   'EERenderObject::FillGhostRecord', 'EERenderObject::PrepareRecordPools'}
    changes = {'_' + e['name'] + suffix for e in controls for suffix in ('$base', '$slot')}
    changes.update('_' + e['name'] for e in controls
                   if '::' not in names[e['name']] or names[e['name']] in new_methods)
    assert changes <= exports and {'_' + e['name'] for e in controls} <= exports
    exports -= changes
    assert digest(exports) == 'a0a01f79b2096ab2b944efbac6123e9260b758f907aa7f23b457d0c20fa54fc0'
    symbols_added = {'_' + e['name'] + suffix for e in events for suffix in ('$base', '$slot')}
    symbols_added.update('_' + e['name'] for e in events if names[e['name']] in EVENT_GLOBALS)
    assert symbols_added <= exports, symbols_added - exports
    assert {'_' + e['name'] for e in events} <= exports
    exports -= symbols_added
    assert digest(exports) == '2ffd199a7a635b598a0703736b5c66534f86e5f54f18d18067d5e2edb11c8092'
    new = {'_' + n + suffix for n in EXTENSIONS for suffix in ('$base', '$slot')}
    new.update('_' + n for n in NEW_GLOBALS)
    assert new <= exports, new - exports
    assert {'_' + n for n in EXTENSIONS} <= exports
    exports -= new
    assert digest(exports) == '3a55d6ad44b5c068e05d8e8149eef8385990c82174691c9d4b83a6ba24c77e82'
    added = {'_' + n + suffix for n in ADDED for suffix in ('', '$base', '$slot')}
    assert added <= exports, added - exports
    pane = {'__Z13UIGetPaneClipv', '__ZN9UIControl11SetPaneClipERK10UIPaneClip'}
    assert pane <= exports, pane - exports
    obj = GAME / 'obj'
    draw, = obj.glob('*__DX7Rasterizer_Draw2D.cpp.o')
    assert '__Z13UIGetPaneClipv' in symbols(draw, '-uj')
    assert '__Z13UIGetPaneClipv' in symbols(obj / 'Low-Level_Engine__User_Interface__UIForm.cpp.o', '-gUj')
    setter = '__ZN9UIControl11SetPaneClipERK10UIPaneClip'
    assert setter in symbols(obj / 'Low-Level_Engine__User_Interface__UIControl.cpp.o', '-gUj')
    survivor = '__ZN20EECPPersonnelRequest16PopSurvivingUnitEv'
    assert survivor in exports
    for consumer in ('EECPASGAir', 'EECPAttackSubGroup'):
        calls = symbols(obj / ('Empire_Earth__AI_Thread__' + consumer + '.cpp.o'), '-uj')
        assert survivor in calls, consumer
    assert digest(exports - {survivor}) == '2313ca2c7f1a798121aa312cd0d3fa832384eda191d873d80b8779f01c5f144f'
    assert digest(exports - pane - {survivor}) == '60ac85da1a5c593132da20300fe58a25b2312c7287be14fb7e78cf222ad228d4'
    assert digest(exports - added - pane - {survivor}) == '6fc96d5f8a611301bfa0499c7efaaf67a968ee3b4dc8ade2b5d119bc0610b1ed'
    aoc = symbols(AOC, '-gUj')
    chains = {n for n in aoc if n.endswith('$next')}
    assert len(chains) == 410
    assert digest(chains) == '19a0495a9982f9fd6c1bece8d71a3bc3ff636b520ef5cfc15813bdb92b70fba0'
    assert not aoc & (pass_exports | changes | symbols_added | new | added | pane | {survivor})
    imports = symbols(AOC, '-uj')
    assert not aoc & (module_exports | {'_' + n for n in MODULE_ENTRIES})
    assert imports & module_exports == {
        '_' + name for name in MODULE_ENTRIES if names[name] in {'EEAirplaneCrashEffect', 'EEAirplaneCrashSplash'}}
    tick = (GAME / 'obj/Empire_Earth__Physics_Thread__EEPhysics.cpp.o')
    assert '__ZN15EEEffectManager6UpdateEv' in symbols(tick, '-uj')
    # AoC must continue using the host tick with both notifications.
    assert '__ZN9EEPhysics4TickEv' not in aoc
    assert not aoc & {'_' + e['name'] for e in passes}
    assert imports & pass_exports == {'_' + e['name'] for e in passes if names[e['name']] == 'EEFindShotLocation'}
    expected_calls = {'EEComputerSlotColor', 'EECanShowCommands', 'EEPlaceWallLink'}
    assert imports & changes == {'_' + e['name'] for e in controls if names[e['name']] in expected_calls}
    assert imports & added == {'_' + CREDIT, '_' + TAGS}, imports & added

    table = (GAME / 'EEModOverridables.c').read_text()
    expected_entries = [dict(name=name, kind=kind, signature=signature, unit='Empire Earth/' + source)
                        for name, (kind, signature, source) in (ADDED | EXTENSIONS).items()]
    for mark in expected_entries + events + controls + passes + module:
        name, kind, unit = mark['name'], mark['kind'], mark['unit']
        assert marks.count(mark) == 1, name
        slot = marks.index(mark)
        code = {'simulation': 0, 'ai': 1, 'presentation': 2}[kind]
        assert f'{{"{name}", {code}, &kSlot{slot}, (void*)&kBase{slot}}}' in table, name
        path = GAME / 'obj' / (unit.replace(' ', '_').replace('/', '__') + '.entry.ll')
        ir = path.read_text()
        assert f'@"{name}$slot" = dso_local global ptr @"{name}$base"' in ir, name
        entry = ir.split('; the marked function ' + name + ':', 1)[1].split('\n}', 1)[0]
        assert f'load ptr, ptr @"{name}$slot"' in entry and 'musttail call' in entry, name
        if name in MODULE_ENTRIES and names[name] != 'EEEffectManager::Update':
            expected = 4 if names[name] == 'EEGraphicObject::AcquireMediaModel' else 1
            assert len(re.findall(r'\b(?:call|invoke) .*?@' + name + r'\(', ir)) == expected, name
        if names[name] in PASS_GLOBALS or name in NEW_GLOBALS or name in (VISIBILITY, EXIT, SORT):
            expected = 5 if name == "_Z16EEGetCameraRangel" else 1
            assert len(re.findall(r'\b(?:call|invoke) .*?@' + name + r'\(', ir)) == expected, name
    for source, name in [('Units/EEUnit', CREDIT), ('Graphics Thread/EEEDamagedEffect', TAGS)]:
        stem = source.replace(' ', '_').replace('/', '__')
        obj = GAME / 'obj' / ('Empire_Earth__' + stem + '.cpp.o')
        assert '_' + name in symbols(obj, '-uj'), obj.name
        ir = (AOC.parent / 'texts/Empire Earth' / (source + '.ll')).read_text()
        count = len(re.findall(r'\b(?:call|invoke) .*?@' + name + r'\(', ir))
        assert count == (2 if name == TAGS else 1), (source, count)
    print('PASS 150 arm64 entries and caller checks, original host interface and 410 AoC chains')


if __name__ == '__main__':
    check()
