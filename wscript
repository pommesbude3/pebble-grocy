# Build-Skript für pebble-tool (SDK 3/4, waf).
# 'pebble build' erwartet diese Datei im Projekt-Root – ohne sie
# bricht der Build mit "This project is very outdated..." ab.

def options(opt):
    opt.load('pebble_sdk')


def configure(ctx):
    ctx.load('pebble_sdk')


def build(ctx):
    ctx.load('pebble_sdk')
    ctx.pbl_program(source=ctx.path.ant_glob('src/**/*.c'),
                    target='pebble-app.elf')
