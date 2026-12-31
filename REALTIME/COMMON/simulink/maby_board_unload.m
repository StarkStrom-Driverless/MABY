function maby_board_unload()

    genDir = maby_board_dir();
    if isempty(genDir)
        return;
    end
    dirs = strsplit(path, pathsep);
    dirs = dirs(startsWith(dirs, [genDir filesep]));

    running = find_system('SearchDepth', 0, 'BlockDiagramType', 'model');
    for k = 1:numel(running)
        if ~strcmp(get_param(running{k}, 'SimulationStatus'), 'stopped')
            error('maby_board:running', '%s laeuft noch - zuerst die Simulation stoppen', running{k});
        end
    end

    loaded = find_system('SearchDepth', 0, 'BlockDiagramType', 'library');
    loaded = loaded(startsWith(get_param(loaded, 'FileName'), [genDir filesep]));
    dirty = loaded(strcmp(get_param(loaded, 'Dirty'), 'on'));
    if ~isempty(dirty)
        error('maby_board:dirty', 'Ungespeicherte Aenderungen in %s - zuerst speichern oder schliessen', strjoin(dirty, ', '));
    end
    for k = 1:numel(loaded)
        close_system(loaded{k}, 0);
    end

    for k = 1:numel(dirs)
        mex = dir(fullfile(dirs{k}, ['*.' mexext]));
        for j = 1:numel(mex)
            [~, name] = fileparts(mex(j).name);
            clear(name);
        end
    end
    if ~isempty(dirs)
        rmpath(dirs{:});
    end

end
