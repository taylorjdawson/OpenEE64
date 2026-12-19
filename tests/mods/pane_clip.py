"""Compile the actual pane scope, mapping and text intersection over synthetic vertices."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
lle = root / 'src/Low-Level Engine'
form = (lle / 'User Interface/UIForm.cpp').read_text()
draw = (lle / 'Graphics Engine/DX7 Display Plug-ins/Common/DX7Rasterizer Draw2D.cpp').read_text()
assert form.count('UIPaneScope theClip(') == 5
assert draw.count('DX7MapQuad(') == 4
assert 'this->mCopiedPaneClip = this->mPaneClip;' in (lle / 'User Interface/UIControl.cpp').read_text()
scope = form[form.index('static thread_local const UIPaneClip*'):form.index('long UIForm::DrawWindowClippedText(')]
text = form[form.index('    GERectangle inRectangle = inWindow;'):]
mapping = draw[draw.index('enum DX7MapKind'):draw.index('// DEVIATION: not in the original (GERasterizer::Begin2DBatch)')]
with tempfile.TemporaryDirectory() as folder:
    work = Path(folder)
    (work / 'scope.inc').write_text(scope + mapping)
    (work / 'text.inc').write_text(text[:text.index('    std::vector<GERectangle> theRectangles;')])
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', root / 'include', '-I', work, Path(__file__).with_suffix('.cpp'), '-o', work / 'test'], check=True)
    subprocess.run([work / 'test'], check=True)
print('PASS nested pane restore, mapped and unmapped quads, UV crop and text bounds')
