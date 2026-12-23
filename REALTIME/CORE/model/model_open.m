function model_open(mdl)

    if nargin < 1 || isempty(mdl)
        mdl = 'model';
    end

    here = fileparts(mfilename('fullpath'));
    addpath(fullfile(fileparts(fileparts(here)), 'COMMON', 'simulink'));
    try
        maby_board();
    catch err
        warning('model_open:board', '%s', err.message);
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

    if ~isempty(getenv('MABY_NO_AUTOBUILD'))
        return;
    end

    t = timer('StartDelay', 0.5, 'ExecutionMode', 'singleShot', ...
              'TimerFcn', @(tmr, ~) model_open_build(tmr, mdl));
    start(t);

end

function model_open_build(tmr, mdl)
    stop(tmr);
    delete(tmr);

    try
        model_build(mdl);
    catch err
        warning('model_open:build', 'Build von %s fehlgeschlagen: %s', mdl, err.message);
    end
end
