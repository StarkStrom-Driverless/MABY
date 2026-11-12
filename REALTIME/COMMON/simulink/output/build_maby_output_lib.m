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


    def = legacy_code('initialize');
    def.SFunctionName = 'maby_output_sfcn';
    def.StartFcnSpec  = 'void sl_maby_output_create(uint8 p1, uint8 p2, uint8 work1[1])';
    def.TerminateFcnSpec = 'void sl_maby_output_destroy(uint8 p1, uint8 p2)';
    def.OutputFcnSpec = 'void sl_maby_output_write(uint8 p1, uint8 p2, boolean u1)';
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
    pt.Name     = 'bank';
    pt.Prompt   = 'Bank (A, B, ...)';
    pt.Type     = 'edit';
    pt.Evaluate = 'off';
    pt.Tunable  = 'off';
    pt.Value    = 'A';

    pt = find_param(m, names{2});
    pt.Name     = 'id';
    pt.Prompt   = 'ID (0..15)';
    pt.Type     = 'edit';
    pt.Evaluate = 'on';
    pt.Tunable  = 'off';
    pt.Value    = '0';

    for k = 1:numel(m.Parameters)
        if strcmp(m.Parameters(k).Name, 'ShowSpec')
            m.Parameters(k).Visible = 'off';
            m.Parameters(k).Value   = 'off';
        end
    end


    m.Initialization = strjoin({ ...
        'bank = strtrim(bank);'
        'if numel(bank) ~= 1 || ~isletter(bank)'
        '    error(''bank must be a charachter (z. B. A).'');'
        'end'
        'if ~isscalar(id) || id < 0 || id > 15 || id ~= fix(id)'
        '    error(''id must be a number between 0 and 15'');'
        'end'
        'bank_u8 = uint8(upper(bank));'
        'id_u8   = uint8(id);'
        }, newline);

    set_param(blk, 'Parameters', 'bank_u8, id_u8');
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
