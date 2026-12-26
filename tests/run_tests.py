#!/usr/bin/env python3
"""Canonical host tests. Requires a C99 compiler, Python3 and Node.js."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--no-sanitize', action='store_true', help='disable Address/UndefinedBehavior sanitizers')
args = parser.parse_args()
compiler = os.environ.get('CC', 'cc')
if not shutil.which(compiler) or not shutil.which('node'):
    raise SystemExit('A C compiler (CC or cc) and node are required.')
src = ROOT / 'src/c'
tests = ROOT / 'tests'
units = {
 'terminal':['terminal.c','text_fs.c','code_runtime.c','vendor/elk.c'], 'brand':[], 'toasters':[], 'render_plan':['render_plan.c'], 'paint_render':[], 'syntax_cache':['syntax.c','syntax_cache.c'], 'wallpaper':[], 'control_panel':[], 'alarms':['alarms.c'], 'calendar':['calendar.c'],
 'editor_themes':['editor_themes.c'], 'preferences':['preferences.c'],
 'runtime':['code_runtime.c','vendor/elk.c'], 'syntax':['syntax.c'],
 'text_edit':['text_edit.c'], 'world_time':['world_time.c'],
 'window_geometry':['window_geometry.c'], 'window_controls':['window_geometry.c'],
 'clock_extras':['alarms.c','world_time.c'],
 'text_fs':['text_fs.c'], 'file_transfer':['file_transfer.c','text_fs.c'],
}
ui = ['terminal_ui','app','documents_ui_v2','edit_window_ui_v2','optimization_ui','saver_ui']
with tempfile.TemporaryDirectory(prefix='macintosh-tests-') as temporary:
    for name in list(units) + ui:
        executable = str(Path(temporary) / name)
        flags = ['-std=c99','-DJS_OPT','-Wall','-Wextra','-Wno-unused-function','-Wno-unused-variable','-Wno-unused-parameter']
        if not args.no_sanitize:
            flags += ['-fsanitize=address,undefined','-fno-omit-frame-pointer','-g']
        includes = ['-I'+str(tests), '-I'+str(src)]
        if name in ('text_fs','file_transfer','terminal'):
            includes.insert(0, '-I'+str(tests/'fs_pebble'))
        if name == 'preferences':
            flags += ['-DPREFS_TEST']
        sources = units.get(name)
        if name in ui:
            flags += ['-DAPP_SHARED_STORAGE']
            sources = [p.name for p in sorted(src.glob('*.c')) if p.name != 'main.c'] + ['vendor/elk.c']
        command = [compiler]+flags+includes+[str(tests/('test_'+name+'.c'))]+[str(src/p) for p in sources]+['-lm','-o',executable]
        result = subprocess.run(command, text=True, capture_output=True)
        if result.returncode:
            print(result.stdout, end='');print(result.stderr, end='')
            raise SystemExit('Compile failed: '+name)
        subprocess.run([executable], check=True, cwd=ROOT)
    for script in sorted(tests.glob('test_*.js')):
        subprocess.run(['node',str(script)], check=True, cwd=ROOT)
print('All Macintosh host tests passed.')
