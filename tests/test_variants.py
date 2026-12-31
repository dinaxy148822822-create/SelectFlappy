from pathlib import Path
import json
import re
import unicodedata

root = Path(__file__).resolve().parents[1]
configs = {
    'rootless': ('iphoneos-arm64', 'firmware (>= 15.0)'),
    'rootful': ('iphoneos-arm', 'firmware (>= 14.0)'),
    'rootful-legacy': ('iphoneos-arm', 'firmware (>= 12.0), firmware (<< 14.0)'),
}
for variant, (arch, dependency) in configs.items():
    text = (root / 'packaging' / (variant + '.control')).read_text(encoding='utf-8')
    props = dict(line.split(': ', 1) for line in text.splitlines() if ': ' in line)
    assert props['Architecture'] == arch, variant
    assert dependency in props['Depends'], variant
    assert props['Package'] == 'local.selectflappy', variant
    assert props['Name'] == 'SelectFlappy', variant
    assert props['Version'] == '1.0.3', variant
    assert props['Section'] == 'Tweaks', variant
    assert props['Maintainer'] == 'Local Build' and props['Author'] == 'Local Build', variant
    assert 'mobilesubstrate' in props['Depends'], variant
assert (root / 'control').read_text(encoding='utf-8') == (root / 'packaging' / 'rootless.control').read_text(encoding='utf-8')

source = (root / 'Tweak.xm').read_text(encoding='utf-8')
assert 'majorVersion!=16' not in source
assert 'majorVersion<12' in source
assert '[UIAction actionWithHandler:' not in source
assert 'if(@available(iOS 13.0,*))' in source
assert 'initWithFrame:origin.screen.bounds' in source
assert 'SelectFlappy.state.v1' in source and 'SelectFlappy.best.v1' in source and 'SelectFlappy.sound.enabled.v1' in source
assert 'SelectBlocks' not in source and 'SBGameController' not in source and 'SPDPad' not in source
assert 'flGameValid(&temp)' in source
for cue in ('SPFX_FLAP', 'SPFX_SCORE', 'SPFX_HIT', 'SPFX_DIE'):
    assert cue in source, cue
assert 'SPFX_OVER' not in source and 'SPFX_DOT' not in source and 'SPFX_POWER' not in source
assert 'minimumPressDuration=.5' in source
assert '@interface SPFlappyBoard : UIView' in source and 'SPBoard' not in source and 'SPHud' not in source

audio = (root / 'SPAudio.h').read_text(encoding='utf-8')
assert 'SelectFlappy.sound.enabled.v1' in audio and 'SelectFlappyAudio-v1' in audio
assert 'SelectPacman' not in audio

makefile = (root / 'Makefile').read_text(encoding='utf-8')
assert 'TARGET = iphone:clang:latest:12.0' in makefile
assert 'TARGET = iphone:clang:latest:14.0' in makefile
assert 'TARGET = iphone:clang:latest:15.0' in makefile
assert 'TWEAK_NAME = SelectFlappy' in makefile
assert 'SelectFlappy_FILES = Tweak.xm' in makefile
assert 'SelectFlappy_CFLAGS = -fobjc-arc' in makefile
assert 'SelectFlappy_FRAMEWORKS = UIKit Foundation WebKit AudioToolbox QuartzCore' in makefile

workflow = (root / '.github' / 'workflows' / 'build.yml').read_text(encoding='utf-8')
for needle in ['SelectFlappy_${VERSION}_${VARIANT}.deb', 'SelectFlappy-packages', 'SelectFlappy ${VERSION}', 'RELEASE-NOTES-RU.md', 'tests/validate_package.py', 'tests/test_glyphs.js', 'tests/test_render.c', 'tests/test_sound.c', 'tests/test_game.c', 'scripts/build.sh', 'SelectFlappy.plist']:
    assert needle in workflow, needle
assert 'SelectBlocks' not in workflow and 'SelectPacman' not in workflow and 'selectpacman' not in workflow
plist = (root / 'SelectFlappy.plist').read_text(encoding='utf-8')
assert 'com.apple.UIKit' in plist
assert not (root / 'SelectPacman.plist').exists()

def normalize(word):
    text = unicodedata.normalize('NFKC', word).lower()
    text = unicodedata.normalize('NFD', text)
    return ''.join(ch for ch in text if not ('\u0300' <= ch <= '\u036f' or '\u064b' <= ch <= '\u065f' or ch in '\u0640\u0670\u061c\u200e\u200f\u200b' or '\u2066' <= ch <= '\u2069')).strip()

aliases = json.loads((root / 'TriggerWords.json').read_text(encoding='utf-8'))
assert len(aliases) >= 24 and len(set(aliases)) == len(aliases)
assert all(isinstance(a, str) and normalize(a) for a in aliases)
assert len({normalize(a) for a in aliases}) == len(aliases)
for needle in ('flappy', 'flappy bird', 'flappybird', 'flappy-bird', 'флэппи', 'флэппи берд', 'フラッピー', '플래피 버드', '像素鸟'):
    assert needle in aliases, needle
header = (root / 'TriggerWords.h').read_text(encoding='utf-8')
match = re.search(r'NSArray \*words=@\[(.*?)\];', header, re.S)
assert match, 'alias array not found in TriggerWords.h'
native = re.findall(r'@"([^"]*)"', match.group(1))
assert native == aliases, (native, aliases)
assert header.count('SPSelectionScriptTemplate') == 1
assert 'NSString *const SPSelectionScriptTemplate = @"' in header
assert 'const names=new Set(%@)' in header
assert 'function' not in header
literal = re.search(r'NSString \*const SPSelectionScriptTemplate = @"(.*)";\n', header, re.S)
assert literal, 'script template literal not found'
decoded = literal.group(1).replace('\\\\', '\\').replace('\\"', '"')
template = (root / 'tests' / 'selection-template.js').read_text(encoding='utf-8').strip()
assert decoded == template, 'TriggerWords.h script template drifted from tests/selection-template.js'
print('PASS: three package variants, firmware ranges, workflow, persistence keys, alias sync and script template.')
