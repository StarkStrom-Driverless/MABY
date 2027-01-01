function maby_toolstrip(target)

    p = maby_project();
    [targets, boards] = maby_target_list();
    select = nargin > 0;

    if ~select
        target = getappdata(0, 'maby_target');
        loaded = maby_board();
        if isempty(target) || ~any(strcmp(targets, target)) || ...
                (~isempty(loaded) && ~any(strcmp(targets, target) & strcmp(boards, loaded)))
            hit = find(strcmp(boards, loaded), 1, 'last');
            if isempty(hit)
                hit = numel(targets);
            end
            target = targets{hit};
        end
    elseif ~any(strcmp(targets, target))
        error('maby_toolstrip:target', 'Target ''%s'' unbekannt, vorhanden: %s', target, strjoin(targets, ', '));
    end
    setappdata(0, 'maby_target', target);

    folder = fullfile(p.build, 'toolstrip');
    write_component(folder, targets, target);

    old = getappdata(0, 'maby_toolstrip');
    if ~isempty(old) && ~strcmp(old, folder) && any(strcmp(strsplit(path, pathsep), old))
        rmpath(old);
    end
    addpath(folder);
    setappdata(0, 'maby_toolstrip', folder);

    if select
        start(timer('StartDelay', 0.2, 'TimerFcn', @(~, ~) slReloadToolstripConfig, 'StopFcn', @(t, ~) delete(t)));
    else
        slReloadToolstripConfig;
    end

end

function write_component(folder, targets, target)

    jsonDir = fullfile(folder, 'resources', 'json');
    if ~isfolder(jsonDir)
        mkdir(jsonDir);
    end

    actions = {
        action('mabyTargetAction', target, 'Plattform auswaehlen', '')
        action('mabyBuildAction', 'Build', 'Modellcode erzeugen und Programm inkrementell bauen', 'maby_toolstrip_run(''build'')')
        action('mabyFullAction', 'Full-Build', 'Build-Ordner und Modellcode loeschen, alles neu bauen', 'maby_toolstrip_run(''full'')')
        action('mabyBuildFlashAction', 'Build + Flash', 'Bauen und danach das Image flashen', 'maby_toolstrip_run(''buildflash'')')
        action('mabyFlashAction', 'Flash', 'Flashen ohne neuen Modellcode', 'maby_toolstrip_run(''flash'')')
        action('mabyLogAction', 'Log-Fenster', 'Ausgabe zusaetzlich in einem eigenen Fenster zeigen', 'maby_log_window')};

    items = cell(1, numel(targets));
    for k = 1:numel(targets)
        id = sprintf('mabyTarget%dAction', k);
        actions{end + 1, 1} = action(id, targets{k}, ['Plattform ' targets{k}], sprintf('maby_toolstrip(''%s'')', targets{k})); %#ok<AGROW>
        items{k} = struct('type', 'ListItem', 'id', sprintf('mabyTarget%dItem', k), 'action', id);
    end

    dropdown = struct('type', 'DropDownButton', 'id', 'mabyTargetButton', 'action', 'mabyTargetAction', 'popupName', 'mabyTargetPopup');
    sections = {
        section('mabyTargetSection', 'PLATTFORM', {dropdown})
        section('mabyBuildSection', 'BUILD', {button('mabyBuild'), button('mabyFull')})
        section('mabyFlashSection', 'FLASH', {button('mabyBuildFlash'), button('mabyFlash')})
        section('mabyLogSection', 'AUSGABE', {button('mabyLog')})};
    tab = node('Tab', 'mabyTab', 'MABY', sections);
    popup = struct('type', 'PopupList', 'id', 'mabyTargetPopup', 'children', {items});

    write_json(fullfile(jsonDir, 'mabyTab.json'), entries({tab}));
    write_json(fullfile(jsonDir, 'mabyPopups.json'), entries({popup}));
    write_json(fullfile(jsonDir, 'mabyActions.json'), entries(actions));

    component = struct('type', 'config.ComponentData', 'content', struct('Name', 'maby'));
    plugin = struct('version', '1.0', 'packageUris', {{}}, 'entries', {{component}});
    write_json(fullfile(folder, 'resources', 'sl_toolstrip_plugins.json'), plugin);

end

function a = action(id, text, description, command)
    a = struct('type', 'Action', 'id', id, 'text', text, 'description', description);
    if ~isempty(command)
        a.commandType = 'Script';
        a.command = command;
    end
end

function b = button(name)
    b = struct('type', 'PushButton', 'id', [name 'Button'], 'action', [name 'Action']);
end

function s = section(id, title, controls)
    columns = cellfun(@(c) struct('type', 'Column', 'children', {{c}}), controls, 'UniformOutput', false);
    s = node('Section', id, title, columns);
end

function n = node(type, id, title, children)
    n = struct('type', type, 'id', id, 'title', title, 'children', {reshape(children, 1, [])});
end

function e = entries(list)
    e = struct('version', '1.0', 'entries', {reshape(list, 1, [])});
end

function write_json(file, data)
    fid = fopen(file, 'w', 'n', 'UTF-8');
    if fid < 0
        error('maby_toolstrip:file', 'Datei nicht schreibbar: %s', file);
    end
    fprintf(fid, '%s\n', jsonencode(data, 'PrettyPrint', true));
    fclose(fid);
end
