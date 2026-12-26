top = '.'
out = 'build'
def options(ctx):
    ctx.load('pebble_sdk')
def configure(ctx):
    ctx.load('pebble_sdk')
def build(ctx):
    ctx.load('pebble_sdk')
    import json
    version = json.loads(ctx.path.find_node('package.json').read())['version']
    binaries = []
    cached_env = ctx.env
    for platform in ctx.env.TARGET_PLATFORMS:
        ctx.env = ctx.all_envs[platform]
        ctx.env.append_value('DEFINES', 'APP_VERSION="{}"'.format(version))
        import os, shutil, subprocess
        if os.environ.get('PEBBLETOSH_CC', 'clang') == 'clang':
            if not shutil.which('clang'):
                ctx.fatal('Pebbletosh Terminal requires Clang for the 128 KiB target; install Clang or use PEBBLETOSH_CC=gcc for size comparison.')
            sdk_cc = ctx.env.CC[0]
            sysroot = subprocess.check_output([sdk_cc, '-print-sysroot'], text=True).strip()
            ctx.env.append_value('LINKFLAGS', ['-Wl,-T,'+ctx.path.find_node('tools/no_unwind.ld').abspath()])
            ctx.env.CC = [shutil.which('clang'), '--target=arm-none-eabi', '--sysroot='+sysroot]
            # Keep outlining to one pass: Clang17 reruns can lose LR in nested outlines.
            ctx.env.append_value('CFLAGS', ['-Oz', '-fomit-frame-pointer', '-Wno-unknown-warning-option', '-Wno-typedef-redefinition', '-Wno-unknown-pragmas', '-fshort-enums', '-fno-unwind-tables', '-fno-asynchronous-unwind-tables', '-mllvm', '-enable-machine-outliner=always', '-fno-unroll-loops'])
        else:
            ctx.env.append_value('CFLAGS', ['-Oz', '-flto', '-fno-fat-lto-objects'])
            ctx.env.append_value('LINKFLAGS', ['-Oz', '-flto'])
        ctx.set_group(ctx.env.PLATFORM_NAME)
        app_elf = '{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
        ctx.pbl_build(source=ctx.path.ant_glob('src/c/**/*.c'), target=app_elf, bin_type='app')
        binaries.append({'platform': platform, 'app_elf': app_elf})
    ctx.env = cached_env
    ctx.set_group('bundle')
    ctx.pbl_bundle(binaries=binaries, js=ctx.path.ant_glob(['src/pkjs/**/*.js']), js_entry_file='src/pkjs/index.js')
