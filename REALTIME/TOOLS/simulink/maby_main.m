function maby_main(cfg, varargin)

    here = fileparts(mfilename('fullpath'));
    addpath(here, fullfile(fileparts(fileparts(here)), 'COMMON', 'simulink'));

    [action, target] = parse_args(varargin);
    if strcmp(action, 'help')
        fprintf('%s\n', usage());
        return;
    end

    p = maby_project(cfg);
    if isempty(action) || isempty(target)
        board = maby_board();
        if ~any(strcmp(board, p.boards))
            board = '';
        end
        if isempty(action) || isempty(board)
            [action, board] = maby_dialog(p, action, board);
            if isempty(action)
                return;
            end
        end
        target = board;
    end
    board = maby_board_parse(target);

    if strcmp(action, 'create')
        if maby_create(p)
            return;
        end
    end
    if ~any(strcmp(board, p.boards))
        error('maby:board', 'Board ''%s'' steht nicht in %s, dort: %s', board, p.json, strjoin(p.boards, ', '));
    end
    if ~strcmp(action, 'create') && ~(isfile(p.json) && isfile(p.model))
        error('maby:create', 'Projekt ist noch nicht angelegt - zuerst "maby --create %s" ausfuehren', board);
    end

    switch action
        case 'create'
            build_libs(board);
            init_model();
            open_model(p);
        case 'update'
            build_libs(board, true);
            open_model(p);
        case 'init'
            maby_board(board);
            open_model(p);
    end
    model_build(p.mdl, board);

end

function [action, target] = parse_args(args)
    action = '';
    target = '';
    for k = 1:numel(args)
        arg = char(args{k});
        if startsWith(arg, '--')
            name = arg(3:end);
            if ~isempty(action) || ~any(strcmp(name, {'create', 'update', 'init', 'build', 'help'}))
                error('maby:usage', 'Unbekannt oder doppelt: %s\n%s', arg, usage());
            end
            action = name;
        elseif isempty(target)
            target = arg;
        else
            error('maby:usage', 'Zu viele Angaben: %s\n%s', arg, usage());
        end
    end
    if isempty(action) && ~isempty(target)
        error('maby:usage', 'Aktion fehlt\n%s', usage());
    end
end

function txt = usage()
    txt = strjoin({
        'maby                    Dialog: Aktion und Board auswaehlen'
        'maby --create <board>   Fehlende Dateien anlegen, alle Libs bauen, Modell einrichten, oeffnen und bauen'
        'maby --update <board>   Nur geaenderte und neue Libs bauen, Modell oeffnen und bauen'
        'maby --init <board>     Vorhandene Libs laden, Modell oeffnen und bauen'
        'maby --build <board>    Modellcode bauen'
        'Ohne <board> gilt das geladene Board, sonst fragt der Dialog.'}, newline);
end

function open_model(p)
    if ~usejava('desktop')
        load_system(p.model);
        return;
    end
    open_system(p.model);
    try
        maby_toolstrip();
    catch err
        warning('maby:toolstrip', 'MABY-Tab konnte nicht geladen werden: %s', err.message);
    end
end

function stop = maby_create(p)
    stop = false;
    cmake = fullfile(p.root, 'CMakeLists.txt');
    if ~isfile(cmake)
        copyfile(fullfile(fileparts(mfilename('fullpath')), 'template', 'CMakeLists.txt'), cmake);
        fprintf('Angelegt: %s\n', cmake);
    end
    if ~isfile(p.params)
        write_file(p.params, 'Kp = 1.0;');
    end
    if ~isfile(p.json)
        boards = strjoin(strcat('"', p.boards, '"'), ', ');
        write_file(p.json, strjoin({
            '{'
            ['    "boards": [' boards '],']
            '    "can": {'
            '        "node": "MABY",'
            '        "channels": {'
            '            "can2": { "dbc": "can/can2.dbc" }'
            '        }'
            '    },'
            '    "eth": {'
            '        "interfaces": {'
            '            "udp0": { "rx": "proto/udp0_rx.proto", "tx": "proto/udp0_tx.proto" }'
            '        }'
            '    }'
            '}'}, newline));
        fprintf('Boards, DBC- und Proto-Dateien in %s eintragen, danach "maby --create" noch einmal ausfuehren.\n', p.json);
        stop = true;
    end
end

function write_file(file, txt)
    fid = fopen(file, 'w');
    if fid < 0
        error('maby:file', 'Datei nicht schreibbar: %s', file);
    end
    fprintf(fid, '%s\n', txt);
    fclose(fid);
    fprintf('Angelegt: %s\n', file);
end
