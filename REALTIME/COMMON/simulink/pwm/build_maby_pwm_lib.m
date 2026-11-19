function build_maby_pwm_lib()

    here   = fileparts(mfilename('fullpath'));
    root   = fileparts(fileparts(fileparts(here)));
    bspDir = fullfile(root, 'BSP');
    platDir = fullfile(root, 'PLAT');
    drvDir = fullfile(bspDir, 'linux', 'pwm');
    memDir = fullfile(platDir, 'linux', 'mem');
    incDir = fullfile(bspDir, '_build', 'include');
    cmnDir = fullfile(root, 'COMMON', 'maby_common');
    prtDir = fullfile(root, 'COMMON', 'maby_print');
    uarDir = fullfile(bspDir, 'linux', 'uart');
    cmnInc = {fullfile(platDir, '_build', 'include'), fullfile(cmnDir, '_build', 'include'), ...
              fullfile(prtDir, '_build', 'include'), fullfile(root, 'COMMON', 'maby_assert', '_build', 'include')};

    old   = pwd;
    guard = onCleanup(@() cd(old));
    cd(here);


    p = strsplit(getenv('PATH'), ':');
    p(contains(p, 'ccache')) = [];
    setenv('PATH', strjoin(p, ':'));


    addpath(fileparts(here));
    [pwmNames, pwmVals] = maby_pin_map(fullfile(bspDir, 'am263p4', 'lp', 'simulink', 'pwm.json'), {'core', 'channel'});


    core = legacy_code('initialize');
    core.SFunctionName = 'maby_pwm_core_sfcn';
    core.StartFcnSpec  = 'void sl_maby_pwm_core_init(uint8 p1, uint16 p2, uint32 p3, uint8 work1[1])';
    core.TerminateFcnSpec = 'void sl_maby_pwm_core_destroy(uint8 p1)';
    core.OutputFcnSpec = 'void sl_maby_pwm_core_update(uint8 p1)';
    core.HeaderFiles   = {'sl_maby_pwm_core.h'};
    core.SourceFiles   = {'sl_maby_pwm_core.c', 'maby_pwm.c', 'maby_mem.c', 'maby_common_io.c', 'maby_print.c', 'maby_uart.c'};
    core.IncPaths      = [{here, incDir}, cmnInc];
    core.SrcPaths      = {here, drvDir, memDir, fullfile(bspDir, 'linux', 'common'), prtDir, uarDir};
    core.SampleTime    = 'inherited';
    core.Options.language = 'C';

    chn = legacy_code('initialize');
    chn.SFunctionName = 'maby_pwm_channel_sfcn';
    chn.StartFcnSpec  = 'void sl_maby_pwm_channel_init(uint8 p1, uint8 p2, uint8 work1[1])';
    chn.TerminateFcnSpec = 'void sl_maby_pwm_channel_destroy(uint8 p1, uint8 p2)';
    chn.OutputFcnSpec = 'void sl_maby_pwm_channel_update(uint8 p1, uint8 p2, double u1)';
    chn.HeaderFiles   = {'sl_maby_pwm_channel.h'};
    chn.SourceFiles   = {'sl_maby_pwm_channel.c', 'maby_pwm.c', 'maby_mem.c', 'maby_common_io.c', 'maby_print.c', 'maby_uart.c'};
    chn.IncPaths      = [{here, incDir}, cmnInc];
    chn.SrcPaths      = {here, drvDir, memDir, fullfile(bspDir, 'linux', 'common'), prtDir, uarDir};
    chn.SampleTime    = 'inherited';
    chn.Options.language = 'C';

    defs = [core, chn];


    legacy_code('sfcn_cmex_generate', defs);
    legacy_code('compile',            defs, {'-DMABY_PLATFORM_LINUX'}); % host simulation -> linux
    legacy_code('sfcn_tlc_generate',  defs);
    legacy_code('rtwmakecfg_generate', defs);


    lib = 'maby_pwm';
    if bdIsLoaded(lib)
        close_system(lib, 0);
    end
    new_system(lib, 'Library');
    legacy_code('slblock_generate', core, lib);
    legacy_code('slblock_generate', chn,  lib);

    cores    = {'PWM0', 'PWM1', 'PWM2', 'PWM3', 'PWM4', 'PWM5', 'PWM6', 'PWM7'};
    prescs   = {'1', '2', '4', '8', '16', '32', '64', '128', '256', '512'};


    blk = [lib '/' core.SFunctionName];
    m = new_mask(blk, ['disp(''MABY_PWM_CORE'');']);
    names = strtrim(strsplit(get_param(blk, 'Parameters'), ','));
    set_popup(m, names{1}, 'core',      'PWM Core',  cores,   'off', 'PWM0');
    set_popup(m, names{2}, 'prescaler', 'Prescaler', prescs, 'off', '1');
    pt = find_param(m, names{3});
    pt.Name     = 'max_counter';
    pt.Prompt   = 'Max counter value';
    pt.Type     = 'edit';
    pt.Evaluate = 'on';
    pt.Tunable  = 'off';
    pt.Value    = '1000';
    m.Initialization = strjoin({ ...
        'if ~isscalar(max_counter) || max_counter < 1 || max_counter > 4294967295 || max_counter ~= fix(max_counter)'
        '    error(''max counter must be an integer between 1 and 4294967295'');'
        'end'
        'max_u32 = uint32(max_counter);'
        'core_u8      = uint8(find(strcmp(core, {''PWM0'',''PWM1'',''PWM2'',''PWM3'',''PWM4'',''PWM5'',''PWM6'',''PWM7''})) - 1);'
        'prescaler_u16 = uint16(str2double(prescaler));'
        }, newline);
    set_param(blk, 'Parameters', 'core_u8, prescaler_u16, max_u32');
    set_param(blk, 'Name', 'MABY_PWM_CORE');


    blk = [lib '/' chn.SFunctionName];
    m = new_mask(blk, ['disp(''MABY_PWM_CHANNEL'');' newline 'port_label(''input'', 1, ''value'');']);
    names = strtrim(strsplit(get_param(blk, 'Parameters'), ','));
    set_popup(m, names{1}, 'channel', 'Channel', pwmNames, 'on', pwmNames{1});
    m.removeParameter(names{2});
    m.Initialization = strjoin({ ...
        ['pwm_cores    = uint8([' sprintf('%d ', pwmVals(:, 1)) ']);']
        ['pwm_channels = uint8([' sprintf('%d ', pwmVals(:, 2)) ']);']
        'core_u8    = pwm_cores(channel);'
        'channel_u8 = pwm_channels(channel);'
        }, newline);
    set_param(blk, 'Parameters', 'core_u8, channel_u8');
    set_param(blk, 'Name', 'MABY_PWM_CHANNEL');


    set_param(lib, 'EnableLBRepository', 'on');
    save_system(lib, fullfile(here, [lib '.slx']));
    close_system(lib, 0);

    addpath(here);
    fprintf('maby_pwm build (%s).\n', here);

end

function m = new_mask(blk, display)
    m = Simulink.Mask.get(blk);
    if isempty(m)
        m = Simulink.Mask.create(blk);
    end
    m.Display = display;
    for k = 1:numel(m.Parameters)
        if strcmp(m.Parameters(k).Name, 'ShowSpec')
            m.Parameters(k).Visible = 'off';
            m.Parameters(k).Value   = 'off';
        end
    end
end

function set_popup(m, old, name, prompt, options, evaluate, value)
    pt = find_param(m, old);
    pt.Name     = name;
    pt.Prompt   = prompt;
    pt.Type     = 'popup';
    pt.TypeOptions = options;
    pt.Evaluate = evaluate;
    pt.Tunable  = 'off';
    pt.Value    = value;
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
