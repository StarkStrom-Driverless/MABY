function build_maby_adc_lib()

    here   = fileparts(mfilename('fullpath'));
    root   = fileparts(fileparts(fileparts(here)));
    bspDir = fullfile(root, 'BSP');
    platDir = fullfile(root, 'PLAT');
    drvDir = fullfile(bspDir, 'linux', 'adc');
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
    [adcNames, adcVals] = maby_pin_map(fullfile(bspDir, 'am263p4', 'lp', 'simulink', 'adc.json'), {'core', 'channel'});


    core = legacy_code('initialize');
    core.SFunctionName = 'maby_adc_core_sfcn';
    core.StartFcnSpec  = 'void sl_maby_adc_core_init(uint8 p1, uint16 p2, uint8 work1[1])';
    core.TerminateFcnSpec = 'void sl_maby_adc_core_destroy(uint8 p1)';
    core.OutputFcnSpec = 'void sl_maby_adc_core_update(uint8 p1)';
    core.HeaderFiles   = {'sl_maby_adc_core.h'};
    core.SourceFiles   = {'sl_maby_adc_core.c', 'maby_adc.c', 'maby_mem.c', 'maby_common_io.c', 'maby_print.c', 'maby_uart.c'};
    core.IncPaths      = [{here, incDir}, cmnInc];
    core.SrcPaths      = {here, drvDir, memDir, fullfile(bspDir, 'linux', 'common'), prtDir, uarDir};
    core.SampleTime    = 'inherited';
    core.Options.language = 'C';

    chn = legacy_code('initialize');
    chn.SFunctionName = 'maby_adc_channel_sfcn';
    chn.StartFcnSpec  = 'void sl_maby_adc_channel_init(uint8 p1, uint8 p2, uint8 work1[1])';
    chn.TerminateFcnSpec = 'void sl_maby_adc_channel_destroy(uint8 p1, uint8 p2)';
    chn.OutputFcnSpec = 'uint16 y1 = sl_maby_adc_channel_update(uint8 p1, uint8 p2)';
    chn.HeaderFiles   = {'sl_maby_adc_channel.h'};
    chn.SourceFiles   = {'sl_maby_adc_channel.c', 'maby_adc.c', 'maby_mem.c', 'maby_common_io.c', 'maby_print.c', 'maby_uart.c'};
    chn.IncPaths      = [{here, incDir}, cmnInc];
    chn.SrcPaths      = {here, drvDir, memDir, fullfile(bspDir, 'linux', 'common'), prtDir, uarDir};
    chn.SampleTime    = 'inherited';
    chn.Options.language = 'C';

    defs = [core, chn];


    legacy_code('sfcn_cmex_generate', defs);
    legacy_code('compile',            defs, {'-DMABY_PLATFORM_LINUX'}); % host simulation -> linux
    legacy_code('sfcn_tlc_generate',  defs);
    legacy_code('rtwmakecfg_generate', defs);


    lib = 'maby_adc';
    if bdIsLoaded(lib)
        close_system(lib, 0);
    end
    new_system(lib, 'Library');
    legacy_code('slblock_generate', core, lib);
    legacy_code('slblock_generate', chn,  lib);

    adcs     = {'ADC0', 'ADC1', 'ADC2', 'ADC3', 'ADC4', 'ADC5'};
    prescs   = {'1', '2', '4', '8', '16', '32', '64', '128', '256', '512'};


    blk = [lib '/' core.SFunctionName];
    m = new_mask(blk, ['disp(''MABY_ADC_CORE'');']);
    names = strtrim(strsplit(get_param(blk, 'Parameters'), ','));
    set_popup(m, names{1}, 'core',      'ADC Core',  adcs,   'off', 'ADC0');
    set_popup(m, names{2}, 'prescaler', 'Prescaler', prescs, 'off', '1');
    m.Initialization = strjoin({ ...
        'core_u8      = uint8(find(strcmp(core, {''ADC0'',''ADC1'',''ADC2'',''ADC3'',''ADC4'',''ADC5''})) - 1);'
        'prescaler_u16 = uint16(str2double(prescaler));'
        }, newline);
    set_param(blk, 'Parameters', 'core_u8, prescaler_u16');
    set_param(blk, 'Name', 'MABY_ADC_CORE');


    blk = [lib '/' chn.SFunctionName];
    m = new_mask(blk, ['disp(''MABY_ADC_CHANNEL'');' newline 'port_label(''output'', 1, ''value'');']);
    names = strtrim(strsplit(get_param(blk, 'Parameters'), ','));
    set_popup(m, names{1}, 'channel', 'Channel', adcNames, 'on', adcNames{1});
    m.removeParameter(names{2});
    m.Initialization = strjoin({ ...
        ['adc_cores    = uint8([' sprintf('%d ', adcVals(:, 1)) ']);']
        ['adc_channels = uint8([' sprintf('%d ', adcVals(:, 2)) ']);']
        'core_u8    = adc_cores(channel);'
        'channel_u8 = adc_channels(channel);'
        }, newline);
    set_param(blk, 'Parameters', 'core_u8, channel_u8');
    set_param(blk, 'Name', 'MABY_ADC_CHANNEL');


    set_param(lib, 'EnableLBRepository', 'on');
    save_system(lib, fullfile(here, [lib '.slx']));
    close_system(lib, 0);

    addpath(here);
    fprintf('maby_adc build (%s).\n', here);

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
