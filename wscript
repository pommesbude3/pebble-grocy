# Build-Skript für die pebble CLI (SDK 4.x, waf 2.1.x).
# 'pebble build' erwartet diese Datei im Projekt-Root – ohne sie bricht der
# Build mit "This project is very outdated..." ab.

def options(opt):
    opt.load('pebble_sdk')


def configure(ctx):
    ctx.load('pebble_sdk')


def _normalize_platform_env(env):
    """SDK-4.44-Bug (emery / Pebble Time 2) umgehen:

    Dort ist env.PLATFORM teilweise eine *Liste* statt eines Dicts. Das
    waf-Extra `report_memory_usage` liest jedoch
    `env.PLATFORM["MAX_RESOURCES_SIZE"]` und bricht dann mit
    "TypeError: list indices must be integers or slices, not str" ab.

    Wir normalisieren PLATFORM auf das zur Plattform passende Dict.
    """
    try:
        platform = env.PLATFORM
    except Exception:
        return
    if not isinstance(platform, (list, tuple)):
        return
    try:
        name = env.PLATFORM_NAME
    except Exception:
        name = None
    chosen = None
    for p in platform:
        if isinstance(p, dict):
            if chosen is None:
                chosen = p
            if name is not None and p.get('NAME') == name:
                chosen = p
                break
    env.PLATFORM = chosen if chosen is not None else {}


def _patch_memory_report():
    """Die Feature-Funktion `memory_usage` robust gegen den SDK-Bug machen.

    In waf 2.1.x löst task_gen.post() die Methoden per getattr(self, name)
    auf – die Einträge in TaskGen.feats/meths sind nur Namen (Strings).
    Wir ersetzen daher die Funktion direkt an der task_gen-Klasse.
    """
    try:
        from waflib.TaskGen import task_gen as task_gen_cls

        original = task_gen_cls.__dict__.get('generate_memory_usage_report')
        if original is None:
            from waflib.extras import report_memory_usage as rmu
            original = rmu.generate_memory_usage_report

        def safe_generate_memory_usage_report(task_gen):
            _normalize_platform_env(task_gen.env)
            try:
                return original(task_gen)
            except Exception:
                # Der Memory-Report ist rein kosmetisch – nie den Build brechen.
                return None

        task_gen_cls.generate_memory_usage_report = safe_generate_memory_usage_report
    except Exception:
        pass


def build(ctx):
    ctx.load('pebble_sdk')

    # 1) Alle Plattform-Environments normalisieren (PLATFORM: Liste -> Dict)
    try:
        for env in getattr(ctx, 'all_envs', {}).values():
            _normalize_platform_env(env)
    except Exception:
        pass

    # 2) Feature-Funktion `memory_usage` gegen den SDK-Bug absichern
    _patch_memory_report()

    ctx.pbl_program(source=ctx.path.ant_glob('src/**/*.c'),
                    target='pebble-app.elf')
