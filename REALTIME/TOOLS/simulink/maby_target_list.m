function [targets, boards] = maby_target_list()

    here = fileparts(mfilename('fullpath'));
    addpath(fullfile(fileparts(fileparts(here)), 'COMMON', 'simulink'));

    [~, found] = maby_board_dir();
    targets = [strcat('linux/', regexprep(found, '^.*/', '')), found];
    boards = [found, found];

end
