%% 
function model_build(mdl, target, elf)
% model_build  Generate the model code and an ASAP2 (A2L) file for XCP.
%
%   model_build(mdl, target)         builds a model for a board, e.g. model_build('model', 'am263p4/maby_lp')
%   model_build(mdl, target, elf)    also fills the A2L ECU addresses from that ELF
%
% Puts the libraries of the board on the path (see maby_board). Output in _BUILD/gen/<board>/, e.g.
% _BUILD/gen/am263p4/lp/: <mdl>_ert_rtw/ (C code), <mdl>_ert_rtw/<mdl>.a2l and
% pins/<mdl>.json (pins used by the MABY blocks, input of the SysConfig step).
% Without an ELF (first build: the ELF is linked by CMake only afterwards) the A2L has no
% addresses; caneo resolves them from the ELF by symbol name. Default ELF: _BUILD/linux/<board>/<mdl>.
%
% Calibration / measurement settings are applied to the loaded model only (the .slx is not saved):
%   - DefaultParameterBehavior = Tunable  -> block parameters live in <mdl>_P and can be edited over XCP
%   - OptimizeBlockIOStorage   = off      -> every block output is a global <mdl>_B member and can be measured

    here   = fileparts(mfilename('fullpath'));
    root   = fileparts(fileparts(here));
    addpath(here);
    addpath(fullfile(root, 'COMMON', 'simulink'));
    if nargin < 2 || isempty(mdl) || isempty(target)
        [~, boards] = maby_board_dir();
        error('model_build:target', 'Modell oder Board fehlt, vorhandene Boards: %s\nBeispiel: model_build(''model'', ''%s'')', ...
            strjoin(boards, ', '), boards{end});
    end
    [board, outDir] = maby_board(target);
    fprintf('model_build: %s, Board %s\n', mdl, board);
    if nargin < 3 || isempty(elf)
        elf = fullfile(root, '_BUILD', 'linux', regexprep(board, '^.*/', ''), mdl);
    end

    altCode  = Simulink.fileGenControl('get', 'CodeGenFolder');
    altCache = Simulink.fileGenControl('get', 'CacheFolder');
    guard = onCleanup(@() Simulink.fileGenControl('set', ...
        'CodeGenFolder', altCode, 'CacheFolder', altCache));
    Simulink.fileGenControl('set', 'CodeGenFolder', outDir, 'CacheFolder', outDir);

    load_system(mdl);
    model_check_pins(mdl, board, fullfile(root, 'BSP', board, 'simulink'));

    % XCP: tunable parameters, measurable block outputs. Only for this build: the previous values and
    % the dirty flag are restored afterwards, so the .slx stays unchanged.
    xcpSettings = {'DefaultParameterBehavior', 'Tunable'; 'OptimizeBlockIOStorage', 'off'};
    wasDirty = get_param(mdl, 'Dirty');
    oldValues = cellfun(@(k) get_param(mdl, k), xcpSettings(:, 1), 'UniformOutput', false);
    restore = onCleanup(@() restore_settings(mdl, xcpSettings(:, 1), oldValues, wasDirty));
    for i = 1:size(xcpSettings, 1)
        set_param(mdl, xcpSettings{i, 1}, xcpSettings{i, 2});
    end

    slbuild(mdl);

    model_export_pins(mdl, board, fullfile(outDir, 'pins'));
    model_export_a2l(mdl, elf, outDir);

end

function restore_settings(mdl, keys, values, wasDirty)
    if ~bdIsLoaded(mdl), return; end
    for i = 1:numel(keys)
        set_param(mdl, keys{i}, values{i});
    end
    set_param(mdl, 'Dirty', wasDirty);
end

function kinds = pin_kinds()
    kinds = {
        'maby_input_sfcn',  'input',  'pin',     'inputs.json'
        'maby_output_sfcn', 'output', 'pin',     'outputs.json'
        'maby_adc_sfcn',    'adc',    'channel', 'adc.json'
        'maby_pwm_sfcn',    'pwm',    'channel', 'pwm.json'
    };
end

function blks = find_blocks(mdl, varargin)
    mdls = cellstr(find_mdlrefs(mdl, 'MatchFilter', @Simulink.match.activeVariants, 'IncludeCommented', 'off'));
    blks = {};
    for m = 1:numel(mdls)
        load_system(mdls{m});
        blks = [blks; find_system(mdls{m}, 'MatchFilter', @Simulink.match.activeVariants, ...
            'LookUnderMasks', 'all', 'FollowLinks', 'on', 'IncludeCommented', 'off', varargin{:})]; %#ok<AGROW>
    end
end

function model_check_pins(mdl, board, jsonDir)
    kinds = pin_kinds();
    msgs = {};
    stale = {};
    blks = find_blocks(mdl, 'BlockType', 'Reference');
    for b = 1:numel(blks)
        msgs{end + 1} = sprintf('%s: Block %s fehlt', blks{b}, get_param(blks{b}, 'SourceBlock')); %#ok<AGROW>
    end
    blks = find_blocks(mdl, 'BlockType', 'S-Function');
    for b = 1:numel(blks)
        get_param(blks{b}, 'LinkStatus');
    end
    for k = 1:size(kinds, 1)
        pins = {};
        file = fullfile(jsonDir, kinds{k, 4});
        if isfile(file)
            pins = jsondecode(fileread(file));
            if ~iscell(pins)
                pins = num2cell(pins);
            end
        end
        names = cellfun(@(p) p.name, pins, 'UniformOutput', false);
        blks = find_blocks(mdl, 'BlockType', 'S-Function', 'FunctionName', kinds{k, 1});
        for b = 1:numel(blks)
            pin = get_param(blks{b}, kinds{k, 3});
            entry = pins(strcmp(pin, names));
            if isempty(entry)
                msgs{end + 1} = sprintf('%s: %s %s fehlt', blks{b}, kinds{k, 2}, pin); %#ok<AGROW>
            elseif ~eval_pin(blks{b}, entry{1})
                stale{end + 1} = sprintf('%s: %s %s', blks{b}, kinds{k, 2}, pin); %#ok<AGROW>
            end
        end
    end
    if ~isempty(msgs)
        error('model_build:board', 'Das Modell passt nicht zum Board %s, dort gibt es nicht:\n  %s', board, ...
            strjoin(regexprep(msgs, '\s+', ' '), '\n  '));
    end
    if ~isempty(stale)
        error('model_build:stale', 'Die Simulink-Libs fuer %s sind aelter als die Pin-Listen - build_libs(''%s'') ausfuehren:\n  %s', ...
            board, board, strjoin(regexprep(stale, '\s+', ' '), '\n  '));
    end
end

function ok = eval_pin(blk, entry)
    try
        Simulink.Block.eval(blk);
    catch
        ok = false;
        return;
    end
    values = mask_values(blk);
    fields = intersect(fieldnames(values), fieldnames(entry));
    ok = ~isempty(fields) && all(cellfun(@(f) isequal(values.(f), entry.(f)), fields));
end

function model_export_pins(mdl, board, pinDir)
    kinds = pin_kinds();
    entries = {};
    for k = 1:size(kinds, 1)
        blks = find_blocks(mdl, 'BlockType', 'S-Function', 'FunctionName', kinds{k, 1});
        for b = 1:numel(blks)
            entries{end + 1} = struct( ...
                'block',  regexprep(blks{b}, '\s+', ' '), ...
                'type',   kinds{k, 2}, ...
                'pin',    get_param(blks{b}, kinds{k, 3}), ...
                'values', mask_values(blks{b})); %#ok<AGROW>
        end
    end

    if ~exist(pinDir, 'dir')
        mkdir(pinDir);
    end
    file = fullfile(pinDir, [mdl '.json']);
    fid = fopen(file, 'w', 'n', 'UTF-8');
    if fid < 0
        error('model_build:pins', '%s kann nicht geschrieben werden', file);
    end
    fprintf(fid, '%s\n', jsonencode(struct('model', mdl, 'board', board, 'blocks', {entries}), 'PrettyPrint', true));
    fclose(fid);
    fprintf('Pins: %d -> %s\n', numel(entries), file);
end

function values = mask_values(blk)
    values = struct();
    vars = get_param(blk, 'MaskWSVariables');
    for i = 1:numel(vars)
        name = regexprep(vars(i).Name, '^maby_p_', '');
        if ~strcmp(name, vars(i).Name)
            values.(name) = double(vars(i).Value);
        end
    end
end

function model_export_a2l(mdl, elf, outDir)
    rtwDir = fullfile(outDir, [mdl '_ert_rtw']);
    opts   = {'Folder', rtwDir, 'FileName', mdl, 'IndentFile', true};
    if isfile(elf)
        fprintf('A2L: ECU addresses from %s\n', elf);
        try
            coder.asap2.export(mdl, 'CustomEcuDescriptions', simulink_paths(mdl, rtwDir, [opts, {'MapFile', elf}]));
            fprintf('A2L: %s\n', fullfile(rtwDir, [mdl '.a2l']));
            return;
        catch err
            % An ELF without matching debug info (old build, no -g) must not fail the code generation.
            warning('model_build:a2l', 'A2L with MapFile failed (%s) - exporting without addresses', err.message);
        end
    else
        fprintf('A2L: no ELF at %s -> no ECU addresses (caneo resolves them from the ELF)\n', elf);
    end
    coder.asap2.export(mdl, 'CustomEcuDescriptions', simulink_paths(mdl, rtwDir, opts));
    fprintf('A2L: %s\n', fullfile(rtwDir, [mdl '.a2l']));
end

% ECU descriptions with the Simulink path as LONG_IDENTIFIER of every measurement / characteristic:
%   parameter     model/Sine Wave/Amplitude
%   block output  model/Saturation/out1   (named signal line: model/Saturation/<signal name>)
%   block state   model/Pulse Generator/clockTickCounter
% caneo shows the variable tree by this path; the A2L name stays the C expression (model_B.Saturation).
function ecu = simulink_paths(mdl, rtwDir, opts)
    ecu   = coder.asap2.getEcuDescriptions(mdl, opts{:});
    cdesc = coder.getCodeDescriptor(rtwDir);
    kinds = {'Parameters', 'Characteristic'; 'InternalData', 'Measurement'};
    for k = 1:size(kinds, 1)
        names = find(ecu, kinds{k, 2});
        data  = getDataInterfaces(cdesc, kinds{k, 1});
        for i = 1:numel(data)
            d    = data(i);
            expr = d.Implementation.getExpression();
            if ~any(strcmp(names, expr)), continue; end
            try
                blk = Simulink.ID.getFullName(d.SID);
            catch
                continue;
            end
            leaf = leaf_name(d, expr, blk);
            path = clean([blk '/' leaf]);
            try
                set(ecu, kinds{k, 2}, expr, 'LongIdentifier', path);
            catch err
                warning('model_build:a2l', '%s: %s', expr, err.message);
            end
        end
    end
end

function leaf = leaf_name(d, expr, blk)
    g    = char(d.GraphicalName);
    memb = regexprep(expr, '^.*\.', '');                 % model_B.Sum_o2 -> Sum_o2
    if contains(g, ':')                                   % Dialog:Amplitude, SFunction:p1
        leaf = regexprep(g, '^.*:', '');
        return;
    end
    ports = get_param(blk, 'PortHandles');
    if contains(expr, '_B.')                              % block output
        n   = 1;
        tok = regexp(memb, '_o(\d+)$', 'tokens', 'once');
        if ~isempty(tok), n = str2double(tok{1}); end
        leaf = sprintf('out%d', n);
        if n <= numel(ports.Outport)
            sig = get_param(ports.Outport(n), 'Name');
            if ~isempty(sig), leaf = sig; end
        end
    else                                                  % states: drop the block name prefix
        bname = regexprep(get_param(blk, 'Name'), '[^A-Za-z0-9_]', '');
        leaf  = regexprep(memb, ['^' bname '_'], '');
    end
end

function s = clean(s)
    s = regexprep(s, '\s+', ' ');                         % newlines in block names
    s = strrep(s, '"', '''');
end
