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

    hit = strcmp(folder, folders);
    if ~any(hit)
        error('maby_board:unknown', 'Simulink-Ordner ''%s'' unbekannt, vorhanden:\n  %s', folder, strjoin(folders, '\n  '));
    end
    board = boards{hit};

end
