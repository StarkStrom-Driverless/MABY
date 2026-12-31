function [genDir, boards] = maby_board_dir(board)

    root = fileparts(fileparts(fileparts(mfilename('fullpath'))));
    genDir = '';
    p = getappdata(0, 'maby_project');
    if ~isempty(p)
        genDir = fullfile(p.build, 'gen');
    end

    boards = [dir(fullfile(root, 'BSP', '*', 'simulink')); dir(fullfile(root, 'BSP', '*', '*', 'simulink'))];
    boards = unique(extractAfter({boards.folder}, fullfile(root, 'BSP', filesep)));
    boards = regexprep(boards(endsWith(boards, [filesep 'simulink'])), '.simulink$', '');
    if nargin < 1
        return;
    end

    if ~any(strcmp(board, boards))
        error('maby_board:unknown', 'Board ''%s'' unbekannt, vorhanden: %s', board, strjoin(boards, ', '));
    end
    p = maby_project();
    genDir = fullfile(p.build, 'gen', board);

end
