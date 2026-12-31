function [targets, boards] = maby_target_list()

    here = fileparts(mfilename('fullpath'));
    addpath(fullfile(fileparts(fileparts(here)), 'COMMON', 'simulink'));

    [~, found] = maby_board_dir();
    p = maby_project();
    found = found(ismember(found, p.boards));
    own = found(~strcmp(found, 'linux'));
    targets = [strcat('linux/', regexprep(found, '^.*/', '')), own];
    boards = [found, own];

end
