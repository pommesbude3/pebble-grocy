# Build-Skript für pebble-tool (SDK 3/4, waf).
# 'pebble build' erwartet diese Datei im Projekt-Root – ohne sie
# bricht der Build mit "This project is very outdated..." ab.

def options(opt):
    opt.load('pebble_sdk')


def configure(ctx):
    ctx.load('pebble_sdk')


def _patch_memory_report(ctx):
    """Workaround für einen Bug im Pebble SDK 4.x (waf 2.1.x):

    Das waf-Extra `report_memory_usage` liest in generate_memory_usage_report()
    `task_gen.env.PLATFORM["MAX_RESOURCES_SIZE"]`. Im SDK 4.44 ist env.PLATFORM
    an dieser Stelle eine *Liste* statt eines Dicts, daher bricht der Build mit
    "TypeError: list indices must be integers or slices, not str" ab – auch bei
    nur einer targetPlatform.

    Wir ersetzen die Report-Funktion durch eine sichere Variante, die eine
    Listen-Form von PLATFORM normalisiert (bzw. den Report im Zweifel
    überspringt). Der Memory-Report ist rein kosmetisch; der eigentliche
    Build (Kompilieren + .pbw) ist davon nicht betroffen.
    """
    try:
        from waflib.extras import report_memory_usage as rmu
        from waflib.TaskGen import task_gen

        original = rmu.generate_memory_usage_report

        def safe_report(task_gen_obj):
            try:
                platform = task_gen_obj.env.PLATFORM
                if isinstance(platform, (list, tuple)):
                    task_gen_obj.env.PLATFORM = platform[0] if platform else {}
            except Exception:
                pass
            try:
                return original(task_gen_obj)
            except Exception:
                return None

        rmu.generate_memory_usage_report = safe_report

        # Bereits registrierte Feature-Funktionen ersetzen (waf 2.x: task_gen.feats)
        feats = getattr(task_gen, 'feats', None)
        if isinstance(feats, dict):
            for key, funcs in list(feats.items()):
                feats[key] = [
                    safe_report if getattr(f, '__name__', '') == 'generate_memory_usage_report' else f
                    for f in funcs
                ]

        # Bereits erzeugte Task-Generatoren (z. B. message_keys) nachpatchen
        for group in getattr(ctx, 'groups', []):
            for tg in group:
                meths = getattr(tg, 'meths', None)
                if meths:
                    tg.meths = [
                        safe_report if getattr(f, '__name__', '') == 'generate_memory_usage_report' else f
                        for f in meths
                    ]
    except Exception:
        # Der Workaround darf den Build niemals selbst brechen
        pass


def build(ctx):
    ctx.load('pebble_sdk')
    _patch_memory_report(ctx)
    ctx.pbl_program(source=ctx.path.ant_glob('src/**/*.c'),
                    target='pebble-app.elf')
