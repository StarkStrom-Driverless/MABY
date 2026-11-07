"""Erzeugt aus den CAN-DBCs die Simulink-Bloecke (S-Functions) fuer MATLAB.

Pro empfangener (RX-)Nachricht ein Block `CAN<N>_<MSG>`, der lesend auf MABY_SHM_ORGA (shm_orga_get())
zugreift und timestamp + alle Signale als Ausgangsports bereitstellt.
Pro eigener (TX-)Nachricht ein Block `CAN<N>_<MSG>_TX`, der alle Signale als Eingangsports
entgegennimmt und in MABY_SHM_ORGA schreibt; der can-Prozess kodiert und sendet sie.
TX sind die Nachrichten, deren Sender der Knoten `node` ist (siehe gen_decoder.py --node).
Ein Block `maby_can_core` (Dropdown can0..., Baudrate) fuer alle Kanaele.
In der Library maby_can liegen die Nachrichten-Bloecke je Kanal in einem Unterordner `can<N>`.

Wird von gen_decoder.py im Ordner-Modus aufgerufen. Ausgabe in <out>/:
  sl_can<N>_<msg>.[ch], sl_can_core.[ch]       C-Wrapper
  build_maby_can_lib.m, slblocks.m               MATLAB: erzeugt die Library maby_can
"""
from pathlib import Path

from cantools.subparsers.generate_c_source import camel_to_snake_case as snake

MAX_SFCN_NAME = 63


def sl_type(sig):
    """(C-Typ, legacy_code-Typ) des Ausgangs. Skaliert/Float/>32 Bit -> double."""
    if sig.is_float or sig.scale != 1 or sig.offset != 0 or sig.length > 32:
        return "double", "double"
    if sig.length == 1 and not sig.is_signed:
        return "uint8_t", "boolean"
    bits = next(b for b in (8, 16, 32) if sig.length <= b)
    base = f"{'int' if sig.is_signed else 'uint'}{bits}"
    return f"{base}_t", base


def _field_type(sig):
    """C-Typ des Signals im Shared Memory (muss zu c_type() in gen_decoder.py passen)."""
    if sig.is_float or sig.scale != 1 or sig.offset != 0:
        return None  # phys_t: Zuweisung aus double ohne Cast
    if sig.length == 1 and not sig.is_signed:
        return "bool"
    bits = next(b for b in (8, 16, 32, 64) if sig.length <= b)
    return f"{'int' if sig.is_signed else 'uint'}{bits}_t"


def _tx_message_files(ch, m):
    mn = snake(m.name)
    fn = f"sl_{ch}_{mn}_write"
    sigs = [(snake(s.name), s, *sl_type(s)) for s in m.signals]

    params = [f"{ct} in_{sn}" for sn, _, ct, _ in sigs] or ["void"]
    proto = f"void {fn}({', '.join(params)})"

    guard = f"SL_{ch.upper()}_{mn.upper()}_H"
    h = (f"/* AUTOMATISCH ERZEUGT von gen_simulink.py - nicht von Hand aendern. */\n"
         f"#ifndef {guard}\n#define {guard}\n\n#include <stdint.h>\n\n{proto};\n\n#endif\n")

    c = [f"/* AUTOMATISCH ERZEUGT von gen_simulink.py - nicht von Hand aendern. */",
         f'#include "sl_{ch}_{mn}.h"', '#include "shm_orga.h"', "",
         f"{proto} {{",
         "    MABY_SHM_ORGA* shm = shm_orga_get();",
         "",
         "    if (shm == NULL) {  /* z.B. Simulation in MATLAB: keine Shared Memory */",
         "        return;",
         "    }", "",
         f"    struct {ch}_{mn}_encoded_t* msg = &shm->can_tx_shm.{ch}.{mn};", "",
         "    /* Seqlock: ungerade waehrend des Schreibens, gerade danach. Einziger Schreiber ist das Modell. */",
         "    uint32_t seq = msg->seq;",
         "    __atomic_store_n(&msg->seq, seq + 1u, __ATOMIC_RELAXED);",
         "    __atomic_thread_fence(__ATOMIC_RELEASE);", ""]
    for sn, s, ct, _ in sigs:
        ft = _field_type(s)
        cast = f"({ft}) " if ft and ct == "double" else ""
        c.append(f"    msg->{sn} = {cast}in_{sn};")
    c += ["", "    __atomic_store_n(&msg->seq, seq + 2u, __ATOMIC_RELEASE);", "}"]
    return h, "\n".join(c) + "\n", fn, sigs


def _message_files(ch, m):
    mn = snake(m.name)
    fn = f"sl_{ch}_{mn}_read"
    sigs = [(snake(s.name), s, *sl_type(s)) for s in m.signals]

    params = ["uint32_t* out_timestamp"] + [f"{ct}* out_{sn}" for sn, _, ct, _ in sigs]
    proto = f"void {fn}({', '.join(params)})"

    guard = f"SL_{ch.upper()}_{mn.upper()}_H"
    h = (f"/* AUTOMATISCH ERZEUGT von gen_simulink.py - nicht von Hand aendern. */\n"
         f"#ifndef {guard}\n#define {guard}\n\n#include <stdint.h>\n\n{proto};\n\n#endif\n")

    c = [f"/* AUTOMATISCH ERZEUGT von gen_simulink.py - nicht von Hand aendern. */",
         f'#include "sl_{ch}_{mn}.h"', '#include "shm_orga.h"', "",
         f"{proto} {{",
         "    const MABY_SHM_ORGA* shm = shm_orga_get();",
         "",
         "    if (shm == NULL) {  /* z.B. Simulation in MATLAB: keine Shared Memory */",
         "        *out_timestamp = 0;"]
    c += [f"        *out_{sn} = 0;" for sn, _, _, _ in sigs]
    c += ["        return;", "    }", "",
          f"    const struct {ch}_{mn}_decoded_t* msg = &shm->can_shm.{ch}.{mn};", "",
          "    *out_timestamp = msg->timestamp;"]
    for sn, s, ct, _ in sigs:
        cast = "(double) " if ct == "double" else ""
        c.append(f"    *out_{sn} = {cast}msg->{sn};")
    c.append("}")
    return h, "\n".join(c) + "\n", fn, sigs


def _core_files():
    h = ("/* AUTOMATISCH ERZEUGT von gen_simulink.py - nicht von Hand aendern. */\n"
         "#ifndef SL_CAN_CORE_H\n#define SL_CAN_CORE_H\n\n#include <stdint.h>\n\n"
         "void sl_can_core_init(uint8_t channel, uint32_t baudrate, uint8_t* result);\n"
         "void sl_can_core_term(uint8_t channel);\n\n#endif\n")
    c = ("/* AUTOMATISCH ERZEUGT von gen_simulink.py - nicht von Hand aendern. */\n"
         '#include "sl_can_core.h"\n#include "maby_can.h"\n\n'
         "void sl_can_core_init(uint8_t channel, uint32_t baudrate, uint8_t* result) {\n"
         "    MABY_RET ret = maby_can_baudrate(channel, baudrate);\n"
         "    if (ret == MABY_OK) ret = maby_can_start(channel);\n"
         "    *result = (ret == MABY_OK) ? 1 : 0;\n}\n\n"
         "void sl_can_core_term(uint8_t channel) {\n"
         "    maby_can_stop(channel);\n}\n")
    return h, c


def _q(s):
    return s.replace("'", "''")


def message_artifacts(ch, m, node):
    """Alles, was fuer den Simulink-Block einer Nachricht erzeugt wird (ohne Dateien zu schreiben)."""
    mn = snake(m.name)
    tx = node in m.senders
    h, c, fn, sigs = (_tx_message_files if tx else _message_files)(ch, m)
    sfcn = f"maby_{ch}_{mn}{'_tx' if tx else ''}_sfcn"
    if len(sfcn) > MAX_SFCN_NAME:
        raise SystemExit(f"S-Function-Name zu lang ({len(sfcn)} > {MAX_SFCN_NAME}): {sfcn}")

    if tx:
        spec = f"void {fn}(" + ", ".join(f"{lt} u{i + 1}" for i, (_, _, _, lt) in enumerate(sigs)) + ")"
        labels = [s.name for _, s, _, _ in sigs]
        name = f"{ch.upper()}_{m.name}_TX"
    else:
        types = ["uint32"] + [lt for _, _, _, lt in sigs]
        spec = f"void {fn}(" + ", ".join(f"{t} y{i + 1}[1]" for i, t in enumerate(types)) + ")"
        labels = ["timestamp"] + [s.name for _, s, _, _ in sigs]
        name = f"{ch.upper()}_{m.name}"
    row = "    " + ", ".join([
        f"'{sfcn}'", f"'sl_{ch}_{mn}.h'", f"'sl_{ch}_{mn}.c'", f"'{_q(spec)}'",
        f"'{name}'",
        "{" + ", ".join(f"'{_q(l)}'" for l in labels) + "}",
        "true" if tx else "false"])
    return {"tx": tx, "h": h, "c": c, "sfcn": sfcn, "spec": spec, "labels": labels, "name": name, "row": row,
            "h_name": f"sl_{ch}_{mn}.h", "c_name": f"sl_{ch}_{mn}.c"}


def generate_simulink(channels, out_dir, root, num_channels=6, node="MABY", only=None):
    """channels: {'can3': cantools-Database, ...}; root: Pfad nach REALTIME/; node: eigener Knoten (TX).
    only: {'can3': {Nachrichtenname, ...}} - nur diese Nachrichten bekommen einen Block (None: alle)."""
    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    for old in out_dir.glob("sl_can*.[ch]"):  # Reste frueherer Laeufe (z.B. sl_can3_config.*)
        old.unlink()
    root = Path(root).resolve()
    dec_dir = (out_dir.parent / "can_decode").resolve()

    rows = []   # MATLAB-Tabelle der Nachrichten-Bloecke
    for ch in sorted(channels, key=lambda c: int(c[3:])):
        for m in (m for m in channels[ch].messages if m.length > 0):
            if only is not None and m.name not in only.get(ch, ()):
                continue
            art = message_artifacts(ch, m, node)
            (out_dir / art["h_name"]).write_text(art["h"])
            (out_dir / art["c_name"]).write_text(art["c"])
            rows.append(art["row"])
    count = len(rows)


    h, c = _core_files()
    (out_dir / "sl_can_core.h").write_text(h)
    (out_dir / "sl_can_core.c").write_text(c)
    chans = ", ".join(f"'{ch}'" for ch in sorted(channels, key=lambda c: int(c[3:])))
    options = ", ".join(f"'can{i}'" for i in range(max(num_channels, 1 + max((int(c[3:]) for c in channels), default=-1))))

    (out_dir / "slblocks.m").write_text(
        "function blkStruct = slblocks\n\n    Browser.Library = 'maby_can';\n"
        "    Browser.Name    = 'maby_can';\n    Browser.IsFlat  = 0;\n\n    blkStruct.Browser = Browser;\nend\n")

    (out_dir / "build_maby_can_lib.m").write_text(_MATLAB.format(
        root=_q(str(root)), dec_dir=_q(str(dec_dir)),
        msgs=";\n".join(rows), chans=chans, options=options,
        optlist=options.replace("'", "''")))
    return count


_MATLAB = r"""% AUTOMATISCH ERZEUGT von gen_simulink.py - nicht von Hand aendern.
function build_maby_can_lib()

    here   = fileparts(mfilename('fullpath'));
    root   = '{root}';
    decDir = '{dec_dir}';
    bspDir = fullfile(root, 'BSP');
    incDir = fullfile(bspDir, '_build', 'include');
    platDir = fullfile(root, 'PLAT');
    cmnDir = fullfile(root, 'COMMON', 'maby_common');
    prtDir = fullfile(root, 'COMMON', 'maby_print');
    uarDir = fullfile(bspDir, 'linux', 'uart');
    cmnInc = {{fullfile(platDir, '_build', 'include'), fullfile(cmnDir, '_build', 'include'), ...
              fullfile(prtDir, '_build', 'include'), fullfile(root, 'COMMON', 'maby_assert', '_build', 'include'), fullfile(root, 'COMMON', 'maby_perf_mon', '_build', 'include'), fullfile(root, 'COMMON', 'maby_ring', '_build', 'include'), fullfile(root, 'APP', '_build', 'include')}};
    shmDir = fullfile(root, 'COMMON', 'shm_orga');
    canDir = fullfile(root, 'COMMON', 'maby_can');

    old   = pwd;
    guard = onCleanup(@() cd(old));
    cd(here);

    p = strsplit(getenv('PATH'), ':');
    p(contains(p, 'ccache')) = [];
    setenv('PATH', strjoin(p, ':'));

    chans   = {{{chans}}};      % channels with a DBC
    options = {{{options}}};    % channels selectable in maby_can_core

    % {{sfcn, header, source, outputSpec, blockName, portLabels, isTx}}
    msgs = {{
{msgs}
    }};

    defs = [];
    for k = 1:size(msgs, 1)
        d = legacy_code('initialize');
        d.SFunctionName = msgs{{k, 1}};
        d.OutputFcnSpec = msgs{{k, 4}};
        d.HeaderFiles   = msgs(k, 2);
        d.SourceFiles   = {{msgs{{k, 3}}, 'shm_orga.c'}};
        d.IncPaths      = [{{here, fullfile(shmDir, '_build', 'include'), decDir, incDir}}, cmnInc];
        d.SrcPaths      = {{here, shmDir}}; % host simulation: shm_orga_get() == NULL -> outputs 0
        d.SampleTime    = 'parameterized';  % mask parameter sample_time
        d.Options.language = 'C';
        defs = [defs, d]; %#ok<AGROW>
    end

    core = legacy_code('initialize');
    core.SFunctionName    = 'maby_can_core_sfcn';
    core.StartFcnSpec     = 'void sl_can_core_init(uint8 p1, uint32 p2, uint8 work1[1])';
    core.HeaderFiles      = {{'sl_can_core.h'}};
    core.SourceFiles      = {{'sl_can_core.c', 'maby_can.c', 'maby_print.c', 'maby_uart.c'}};
    core.TerminateFcnSpec = 'void sl_can_core_term(uint8 p1)';
    core.IncPaths         = [{{here, incDir, fullfile(canDir, '_build', 'include')}}, cmnInc];
    core.SrcPaths         = {{here, canDir, prtDir, uarDir}}; % host simulation: no IPC attached -> calls return an error
    core.SampleTime       = 'inherited';
    core.Options.language = 'C';

    all = [defs, core];
    legacy_code('sfcn_cmex_generate', all);
    legacy_code('compile',            all, {{'-DMABY_PLATFORM_LINUX', '-DTGTSYS_LINUX'}}); % host simulation -> linux
    legacy_code('sfcn_tlc_generate',  all);
    legacy_code('rtwmakecfg_generate', all);

    lib = 'maby_can';
    if bdIsLoaded(lib)
        close_system(lib, 0);
    end
    new_system(lib, 'Library');

    % maby_can_core: channel (dropdown) + baudrate
    legacy_code('slblock_generate', core, lib);
    blk = [lib '/' core.SFunctionName];
    m = new_mask(blk, 'disp(''maby_can_core'');');
    names = strtrim(strsplit(get_param(blk, 'Parameters'), ','));
    pt = find_param(m, names{{1}});
    pt.Name        = 'channel';
    pt.Prompt      = 'CAN channel';
    pt.Type        = 'popup';
    pt.TypeOptions = options;
    pt.Evaluate    = 'off';
    pt.Tunable     = 'off';
    pt.Value       = options{{1}};
    pt = find_param(m, names{{2}});
    pt.Name     = 'baudrate';
    pt.Prompt   = 'Baudrate [bit/s]';
    pt.Type     = 'edit';
    pt.Evaluate = 'on';
    pt.Tunable  = 'off';
    pt.Value    = '500000';
    m.Initialization = strjoin({{ ...
        'if ~isscalar(baudrate) || baudrate < 1 || baudrate ~= fix(baudrate)'
        '    error(''baudrate must be a positive integer'');'
        'end'
        'channel_u8   = uint8(find(strcmp(channel, {{{optlist}}})) - 1);'
        'baudrate_u32 = uint32(baudrate);'
        }}, newline);
    set_param(blk, 'Parameters', 'channel_u8, baudrate_u32');
    set_param(blk, 'Name', 'maby_can_core');
    set_param([lib '/maby_can_core'], 'Position', [30, 30, 230, 80]);

    % one sub folder per channel with the message blocks
    ycol = 30 * ones(1, numel(chans));
    for c = 1:numel(chans)
        sub = [lib '/' chans{{c}}];
        add_block('built-in/Subsystem', sub, 'Position', [30 + 110 * (c - 1), 120, 120 + 110 * (c - 1), 160]);
        Simulink.SubSystem.deleteContents(sub);
    end

    for k = 1:size(msgs, 1)
        legacy_code('slblock_generate', defs(k), lib);
        src    = [lib '/' msgs{{k, 1}}];
        labels = msgs{{k, 6}};
        n      = numel(labels);
        txt    = '';
        for i = 1:n
            if msgs{{k, 7}}   % TX: signals are inputs, labels on the left
                txt = [txt sprintf('text(0.02, %.4f, ''%s'', ''horizontalAlignment'', ''left'');', ...
                                   1 - (i - 0.5) / n, labels{{i}}) newline]; %#ok<AGROW>
            else
                txt = [txt sprintf('text(0.98, %.4f, ''%s'', ''horizontalAlignment'', ''right'');', ...
                                   1 - (i - 0.5) / n, labels{{i}}) newline]; %#ok<AGROW>
            end
        end
        m = new_mask(src, txt);

        % sample time: -1 = every model step (inherited), 0.02 = every 20 ms; between the
        % sample hits the block keeps its last output.
        names = strtrim(strsplit(get_param(src, 'Parameters'), ','));
        pt = find_param(m, names{{1}});
        pt.Name     = 'sample_time';
        pt.Prompt   = 'Sample time [s] (-1: every model step, 0.02: every 20 ms)';
        pt.Type     = 'edit';
        pt.Evaluate = 'on';
        pt.Tunable  = 'off';
        pt.Value    = '-1';
        m.Initialization = strjoin({{ ...
            'if ~isscalar(sample_time) || ~isnumeric(sample_time) || (sample_time ~= -1 && sample_time <= 0)'
            '    error(''sample_time must be -1 or a positive number (seconds)'');'
            'end'
            }}, newline);
        set_param(src, 'Parameters', 'sample_time');

        c   = find(strcmp(chans, lower(strtok(msgs{{k, 5}}, '_'))));
        dst = [lib '/' chans{{c}} '/' msgs{{k, 5}}];
        h   = max(40, 14 * n);
        add_block(src, dst, 'CopyOption', 'nolink', 'Position', [30, ycol(c), 330, ycol(c) + h]);
        delete_block(src);
        ycol(c) = ycol(c) + h + 20;
    end

    set_param(lib, 'EnableLBRepository', 'on');
    save_system(lib, fullfile(here, [lib '.slx']));
    close_system(lib, 0);

    addpath(here);
    fprintf('maby_can build (%s): %d message blocks (%d TX), %d channels.\n', here, size(msgs, 1), nnz([msgs{{:, 7}}]), numel(chans));

end

function m = new_mask(blk, display)
    m = Simulink.Mask.get(blk);
    if isempty(m)
        m = Simulink.Mask.create(blk);
    end
    m.Display = display;
    try
        m.IconUnits = 'normalized';
    catch
    end
    for k = 1:numel(m.Parameters)
        if strcmp(m.Parameters(k).Name, 'ShowSpec')
            m.Parameters(k).Visible = 'off';
            m.Parameters(k).Value   = 'off';
            m.Parameters(k).Callback = '';  % default callback overwrites MaskDisplay
        end
    end
end

function pt = find_param(m, name)
    pt = [];
    for k = 1:numel(m.Parameters)
        if strcmp(m.Parameters(k).Name, name)
            pt = m.Parameters(k);
            return;
        end
    end
    error('Parameter %s not found.', name);
end
"""
