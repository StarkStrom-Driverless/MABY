function [board, genDir] = maby_board(target)
% maby_board           Show whose block libraries are on the path of this MATLAB session.
% maby_board(target)   Put the libraries of a board on the path, without building them,
%                      e.g. maby_board('am263p4/maby_lp').

    genDir = maby_board_dir();
    dirs = strsplit(path, pathsep);

    if nargin < 1
        board = '';
        libs = {};
        if ~isempty(genDir)
            libs = dirs(startsWith(dirs, [genDir filesep]));
        end
        if ~isempty(libs)
            board = regexprep(extractAfter(libs{1}, [genDir filesep]), '.simulink.*$', '');
        end
        genDir = fullfile(genDir, board);
        if nargout == 0
            if isempty(board)
                fprintf('Keine MABY-Libs im Pfad\n');
            else
                fprintf('MABY-Libs im Pfad: %s\n', board);
            end
            clear board
        end
        return;
    end

    board = maby_board_parse(target);
    genDir = maby_board_dir(board);
    libs = dir(fullfile(genDir, 'simulink', '*', 'build_*_lib.m'));
    libs = {libs.folder};
    built = ~isempty(libs);
    for k = 1:numel(libs)
        built = built && ~isempty(dir(fullfile(libs{k}, '*.slx')));
    end
    if ~built
        error('maby_board:libs', 'Simulink-Libs fuer %s fehlen oder sind unvollstaendig - "maby --create %s" ausfuehren', board, board);
    end

    if ~all(ismember(libs, dirs))
        maby_board_unload();
        addpath(libs{:});
    end
    for k = 1:numel(libs)
        slx = dir(fullfile(libs{k}, '*.slx'));
        load_system(fullfile(libs{k}, slx(1).name));
    end
    fprintf('MABY-Libs im Pfad: %s\n', board);

    if nargout == 0
        clear board
    end

end
