function board = maby_board_parse(target)

    [~, boards] = maby_board_dir();
    folders = strcat('BSP/', strrep(boards, filesep, '/'), '/simulink');
    root = fileparts(fileparts(fileparts(mfilename('fullpath'))));

    folder = regexprep(strrep(strtrim(char(target)), '\', '/'), '/+$', '');
    prefix = [strrep(root, '\', '/') '/'];
    if strncmp(folder, prefix, numel(prefix))
        folder = folder(numel(prefix) + 1:end);
    end
    folder = regexprep(folder, '^\./', '');

    names = strrep(boards, filesep, '/');
    hit = strcmp(folder, folders) | strcmp(folder, names) | strcmp(folder, regexprep(names, '^.*/', ''));
    if nnz(hit) ~= 1
        error('maby_board:unknown', 'Board ''%s'' unbekannt, vorhanden: %s', folder, strjoin(names, ', '));
    end
    board = boards{hit};

end
