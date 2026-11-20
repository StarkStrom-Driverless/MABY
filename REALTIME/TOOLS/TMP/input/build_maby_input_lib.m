function build_maby_input_lib()

    here = fileparts(mfilename('fullpath'));
    root = fullfile(here, '../../..');

    old   = pwd;
    guard = onCleanup(@() cd(old));
    cd(here);

    p = strsplit(getenv('PATH'), ':');
    p(contains(p, 'ccache')) = [];
    setenv('PATH', strjoin(p, ':'));

    defs = [];

    d = legacy_code('initialize');
    d.SFunctionName    = 'maby_input_sfcn';
    d.StartFcnSpec     = 'void sl_maby_input_create(uint8 p1, uint8 p2)';
    d.OutputFcnSpec    = 'void sl_maby_input_read(uint8 p1, uint8 p2, boolean y1[1])';
    d.TerminateFcnSpec = 'void sl_maby_input_destroy(uint8 p1, uint8 p2)';
    d.HeaderFiles      = {'sl_maby_input.h'};
    d.SourceFiles      = {'sl_maby_input.c', 'maby_input.c', 'maby_mem.c', 'maby_common_io.c', 'maby_print.c', 'maby_uart.c'};
    d.IncPaths         = {here, ...
                          fullfile(root, 'BSP/_build/include'), ...
                          fullfile(root, 'PLAT/_build/include'), ...
                          fullfile(root, 'COMMON/maby_common/_build/include'), ...
                          fullfile(root, 'COMMON/maby_print/_build/include'), ...
                          fullfile(root, 'COMMON/maby_assert/_build/include')};
    d.SrcPaths         = {here, ...
                          fullfile(root, 'COMMON/simulink/input'), ...
                          fullfile(root, 'BSP/linux/input'), ...
                          fullfile(root, 'PLAT/linux/mem'), ...
                          fullfile(root, 'BSP/linux/common'), ...
                          fullfile(root, 'COMMON/maby_print'), ...
                          fullfile(root, 'BSP/linux/uart')};
    d.SampleTime       = 'inherited';
    d.Options.language = 'C';
    defs = [defs, d];

    legacy_code('sfcn_cmex_generate', defs);
    legacy_code('compile',            defs, {'-DMABY_PLATFORM_LINUX', '-DTGTSYS_LINUX'});
    legacy_code('sfcn_tlc_generate',  defs);
    legacy_code('rtwmakecfg_generate', defs);

    lib = 'maby_input';
    if bdIsLoaded(lib)
        close_system(lib, 0);
    end
    new_system(lib, 'Library');

    legacy_code('slblock_generate', defs(1), lib);
    blk = [lib '/' 'maby_input_sfcn'];
    m = maby_mask(blk, strjoin({'disp(''maby_input'');', ...
                                'port_label(''output'', 1, ''state'');'}, newline));
    m.addParameter('Type', 'popup', 'Name', 'inputs', 'Prompt', 'Inputs', 'TypeOptions', {'GPIO0_91'}, 'Value', 'GPIO0_91', 'Evaluate', 'on', 'Tunable', 'off');
    m.Initialization = strjoin({'maby_p_bank = uint8([0]);', ...
                                'maby_p_bank = maby_p_bank(inputs);', ...
                                'maby_p_pin_num = uint8([91]);', ...
                                'maby_p_pin_num = maby_p_pin_num(inputs);'}, newline);
    set_param(blk, 'Parameters', 'maby_p_bank, maby_p_pin_num');
    set_param(blk, 'ShowName', 'off');
    set_param(blk, 'BackgroundColor', 'green');
    maby_place(blk, [lib '/' 'maby_input'], [30 30 175 70]);

    set_param(lib, 'EnableLBRepository', 'on');
    save_system(lib, fullfile(here, [lib '.slx']));
    close_system(lib, 0);

    addpath(here);
    fprintf('%s build (%s): %d Bloecke.\n', lib, here, numel(defs));

end

function maby_subsystem(path, pos)
    add_block('built-in/Subsystem', path, 'Position', pos);
    Simulink.SubSystem.deleteContents(path);
end

function m = maby_mask(blk, display)
    names = strtrim(strsplit(get_param(blk, 'Parameters'), ','));
    names = names(~cellfun(@isempty, names));
    m = Simulink.Mask.get(blk);
    if isempty(m)
        m = Simulink.Mask.create(blk);
    end
    for k = numel(m.Parameters):-1:1
        if any(strcmp(m.Parameters(k).Name, names))
            m.removeParameter(m.Parameters(k).Name);
        end
    end
    for k = 1:numel(m.Parameters)
        if strcmp(m.Parameters(k).Name, 'ShowSpec')
            m.Parameters(k).Visible  = 'off';
            m.Parameters(k).Value    = 'off';
            m.Parameters(k).Callback = '';
        end
    end
    m.Display = display;
end

function maby_place(src, dst, pos)
    if strcmp(src, dst)
        set_param(src, 'Position', pos);
    else
        add_block(src, dst, 'CopyOption', 'nolink', 'Position', pos);
        delete_block(src);
    end
end
