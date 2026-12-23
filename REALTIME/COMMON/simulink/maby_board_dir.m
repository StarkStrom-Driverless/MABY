function [genDir, buildDir] = maby_board_dir(board)

    root = fileparts(fileparts(fileparts(mfilename('fullpath'))));
    buildDir = fullfile(root, '_BUILD');
    genDir = fullfile(buildDir, 'gen');
    if nargin < 1
        return;
    end

    found = dir(fullfile(root, 'BSP', '*', '*', 'simulink'));
    found = unique(extractAfter({found.folder}, fullfile(root, 'BSP', filesep)));
    found = regexprep(found(endsWith(found, [filesep 'simulink'])), '.simulink$', '');
    if ~any(strcmp(board, found))
        error('maby_board:unknown', 'Board ''%s'' unbekannt, vorhanden: %s', board, strjoin(found, ', '));
    end
    genDir = fullfile(genDir, board);

end
