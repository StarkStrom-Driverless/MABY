function p = maby_project(cfg)

    if nargin < 1
        p = getappdata(0, 'maby_project');
        if isempty(p)
            error('maby_project:none', 'Kein MABY-Projekt geladen - im Projektordner "maby --init <board>" ausfuehren');
        end
        return;
    end

    p = struct();
    p.maby   = fileparts(fileparts(fileparts(mfilename('fullpath'))));
    p.json   = full_path(cfg.json);
    p.model  = full_path(cfg.model);
    p.params = full_path(cfg.params);
    p.build  = full_path(cfg.build);

    [p.root, p.mdl, ext] = fileparts(p.model);
    if ~strcmp([p.mdl ext], 'model.slx')
        error('maby_project:model', 'Das Modell muss model.slx heissen: %s', p.model);
    end

    [~, found] = maby_board_dir();
    p.boards = found;
    if isfile(p.json)
        try
            json = jsondecode(fileread(p.json));
            p.boards = reshape(cellstr(json.boards), 1, []);
        catch err
            error('maby_project:json', '%s: "boards" nicht lesbar (%s)', p.json, err.message);
        end
        unknown = setdiff(p.boards, found);
        if ~isempty(unknown) || isempty(p.boards)
            error('maby_project:boards', '%s: "boards" leer oder unbekannt (%s), vorhanden: %s', ...
                p.json, strjoin(unknown, ', '), strjoin(found, ', '));
        end
    end

    old = getappdata(0, 'maby_project');
    if ~isempty(old) && ~(strcmp(old.build, p.build) && strcmp(old.root, p.root))
        close_foreign(p);
        maby_board_unload();
        if ~strcmp(old.root, p.root)
            warning('off', 'MATLAB:rmpath:DirNotFound');
            rmpath(old.root);
            warning('on', 'MATLAB:rmpath:DirNotFound');
        end
    else
        close_foreign(p);
    end

    addpath(p.root);
    setappdata(0, 'maby_project', p);

end

function close_foreign(p)
    if ~bdIsLoaded(p.mdl) || strcmp(get_param(p.mdl, 'FileName'), p.model)
        return;
    end
    if strcmp(get_param(p.mdl, 'Dirty'), 'on')
        error('maby_project:dirty', 'Ein anderes Modell "%s" ist offen und nicht gespeichert - zuerst speichern oder schliessen: %s', ...
            p.mdl, get_param(p.mdl, 'FileName'));
    end
    close_system(p.mdl, 0);
end

function file = full_path(file)
    file = regexprep(char(file), '[/\\]+$', '');
    if startsWith(file, '~')
        file = [getenv('HOME') file(2:end)];
    end
    [folder, name, ext] = fileparts(file);
    if isempty(folder)
        folder = pwd;
    end
    [ok, info] = fileattrib(folder);
    if ~ok
        error('maby_project:path', 'Ordner nicht gefunden: %s', folder);
    end
    file = fullfile(info.Name, [name ext]);
end
