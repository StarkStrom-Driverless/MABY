function model_open(mdl)

    if nargin < 1 || isempty(mdl)
        mdl = 'model';
    end

    here = fileparts(mfilename('fullpath'));
    addpath(fullfile(fileparts(fileparts(here)), 'COMMON', 'simulink'));
    board = maby_board();
    if isempty(board)
        [~, boards] = maby_board_dir();
        warning('model_open:board', ['Keine MABY-Libs im Pfad, die MABY-Bloecke sind nicht verlinkt. ' ...
            'Zum Bearbeiten maby_board(''BSP/<board>/simulink'') ausfuehren, vorhanden: %s'], strjoin(boards, ', '));
    end

    if ~usejava('desktop')
        return;
    end

    addpath(fullfile(fileparts(fileparts(here)), 'TOOLS', 'simulink'));
    try
        maby_toolstrip();
    catch err
        warning('model_open:toolstrip', 'MABY-Tab konnte nicht geladen werden: %s', err.message);
    end

    if isempty(board) || ~isempty(getenv('MABY_NO_AUTOBUILD'))
        return;
    end

    t = timer('StartDelay', 0.5, 'ExecutionMode', 'singleShot', ...
              'TimerFcn', @(tmr, ~) model_open_build(tmr, mdl, board));
    start(t);

end

function model_open_build(tmr, mdl, board)
    stop(tmr);
    delete(tmr);

    try
        model_build(mdl, ['BSP/' board '/simulink']);
    catch err
        warning('model_open:build', 'Build von %s fehlgeschlagen: %s', mdl, err.message);
    end
end
