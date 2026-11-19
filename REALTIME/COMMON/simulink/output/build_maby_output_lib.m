function build_maby_output_lib()

    here   = fileparts(mfilename('fullpath'));
    root   = fileparts(fileparts(fileparts(here)));
    bspDir = fullfile(root, 'BSP');
    platDir = fullfile(root, 'PLAT');
    drvDir = fullfile(bspDir, 'linux', 'output');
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
    [pinNames, pinVals] = maby_pin_map(fullfile(bspDir, 'am263p4', 'lp', 'simulink', 'outputs.json'), {'bank', 'pin_num'});
    pinIds = bitor(bitshift(pinVals(:, 1), 8), pinVals(:, 2));


    def = legacy_code('initialize');
    def.SFunctionName = 'maby_output_sfcn';
    def.StartFcnSpec  = 'void sl_maby_output_create(uint16 p1, uint8 work1[1])';
    def.TerminateFcnSpec = 'void sl_maby_output_destroy(uint16 p1)';
    def.OutputFcnSpec = 'void sl_maby_output_write(uint16 p1, boolean u1)';
    def.HeaderFiles   = {'sl_maby_output.h'};
    def.SourceFiles   = {'sl_maby_output.c', 'maby_output.c', 'maby_mem.c', 'maby_common_io.c', 'maby_print.c', 'maby_uart.c'};
    def.IncPaths      = [{here, incDir}, cmnInc];
    def.SrcPaths      = {here, drvDir, memDir, fullfile(bspDir, 'linux', 'common'), prtDir, uarDir};
    def.SampleTime    = 'inherited';
    def.Options.language = 'C';


    legacy_code('sfcn_cmex_generate', def);
    legacy_code('compile',            def, {'-DMABY_PLATFORM_LINUX'}); % host simulation -> linux
    legacy_code('sfcn_tlc_generate',  def);
    legacy_code('rtwmakecfg_generate', def);


    lib = 'maby_output';
    if bdIsLoaded(lib)
        close_system(lib, 0);
    end
    new_system(lib, 'Library');
    legacy_code('slblock_generate', def, lib);

    blk = [lib '/' def.SFunctionName];
    m = Simulink.Mask.get(blk);
    if isempty(m)
        m = Simulink.Mask.create(blk);
    end
    m.Display = ['disp(''maby_output'');' newline 'port_label(''input'', 1, ''state'');'];


    names = strtrim(strsplit(get_param(blk, 'Parameters'), ','));

    pt = find_param(m, names{1});
    pt.Name        = 'pin';
    pt.Prompt      = 'Pin';
    pt.Type        = 'popup';
    pt.TypeOptions = pinNames;
    pt.Evaluate    = 'on';
    pt.Tunable     = 'off';
    pt.Value       = pinNames{1};

    for k = 1:numel(m.Parameters)
        if strcmp(m.Parameters(k).Name, 'ShowSpec')
            m.Parameters(k).Visible = 'off';
            m.Parameters(k).Value   = 'off';
        end
    end


    m.Initialization = ['pin_ids = uint16([' sprintf('%d ', pinIds) ']);' newline 'pin_u16 = pin_ids(pin);'];

    set_param(blk, 'Parameters', 'pin_u16');
    set_param(blk, 'Name', 'maby_output');

    set_param(lib, 'EnableLBRepository', 'on');
    save_system(lib, fullfile(here, [lib '.slx']));
    close_system(lib, 0);

    addpath(here);
    fprintf('maby_output build (%s).\n', here);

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
