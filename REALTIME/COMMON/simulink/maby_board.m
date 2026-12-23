function [board, genDir] = maby_board(target)
% maby_board           Show the active board and put its block libraries on the path.
% maby_board(target)   Switch to another board, e.g. 'am263p4/maby_lp', without building its libraries.

    [genDir, rootDir] = maby_board_dir();
    file = fullfile(rootDir, 'board');

    if nargin < 1
        board = '';
        if isfile(file)
            board = strtrim(fileread(file));
        end
        if isempty(board)
            genDir = '';
            if nargout == 0
                fprintf('Kein Board aktiv - zuerst build_libs ausfuehren\n');
                clear board
            end
            return;
        end
    else
        board = char(target);
    end

    genDir = maby_board_dir(board);
    libs = dir(fullfile(genDir, 'simulink', '*', 'build_*_lib.m'));
    dirs = {libs.folder};
    built = ~isempty(dirs);
    for k = 1:numel(dirs)
        built = built && ~isempty(dir(fullfile(dirs{k}, '*.slx')));
    end
    if ~built
        error('maby_board:libs', 'Simulink-Libs fuer %s fehlen oder sind unvollstaendig - build_libs(''%s'') ausfuehren', board, board);
    end

    if ~all(ismember(dirs, strsplit(path, pathsep))) || nargin > 0
        maby_board_unload();
        addpath(dirs{:});
    end

    if nargin > 0
        fid = fopen(file, 'w');
        if fid < 0
            error('maby_board:file', '%s kann nicht geschrieben werden', file);
        end
        fprintf(fid, '%s\n', board);
        fclose(fid);
    end

    if nargin > 0 || nargout == 0
        fprintf('Aktives Board: %s\n', board);
    end
    if nargout == 0
        clear board
    end

end
