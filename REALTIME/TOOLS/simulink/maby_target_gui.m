function maby_target_gui(action, mdl)

    if nargin < 2 || isempty(mdl)
        mdl = 'model';
    end

    titles = struct('build', 'MABY Build', 'flash', 'MABY Flash');
    isBuild = strcmp(action, 'build');

    fig = uifigure('Name', titles.(action), 'Position', [100 100 900 700]);
    movegui(fig, 'center');

    if isBuild
        grid = uigridlayout(fig, [6 3]);
        grid.RowHeight = {'fit', 'fit', 'fit', '1x', 'fit', '1x'};
    else
        grid = uigridlayout(fig, [4 3]);
        grid.RowHeight = {'fit', 'fit', 'fit', '1x'};
    end
    grid.ColumnWidth = {'fit', 200, '1x'};

    uilabel(grid, 'Text', 'Target:');
    dd = uidropdown(grid, 'Items', {'linux', 'am263p4'}, 'Value', 'linux');
    btn = uibutton(grid, 'Text', 'Run');

    here = fileparts(mfilename('fullpath'));
    addpath(fullfile(fileparts(fileparts(here)), 'COMMON', 'simulink'));
    board = maby_board();

    status = uilabel(grid, 'Text', sprintf('Model: %s, Board: %s', mdl, board));
    status.Layout.Column = [1 3];

    outModel = [];
    if isBuild
        lbl = uilabel(grid, 'Text', 'Simulink Model-Build', 'FontWeight', 'bold');
        lbl.Layout.Column = [1 3];
        outModel = maby_target_gui_area(grid);
    end

    lbl = uilabel(grid, 'Text', 'Target', 'FontWeight', 'bold');
    lbl.Layout.Column = [1 3];
    out = maby_target_gui_area(grid);

    btn.ButtonPushedFcn = @(~, ~) maby_target_gui_run(fig, btn, dd, status, out, outModel, action, mdl);

end

function area = maby_target_gui_area(grid)

    area = uitextarea(grid, 'Editable', 'off', 'FontName', 'Monospaced', 'Value', {''});
    area.Layout.Column = [1 3];

end

function maby_target_gui_run(fig, btn, dd, status, out, outModel, action, mdl)

    btn.Enable = 'off';
    dd.Enable = 'off';
    out.Value = {''};
    if ~isempty(outModel)
        outModel.Value = {''};
    end
    status.Text = sprintf('%s %s laeuft ...', action, dd.Value);
    drawnow;

    log = @(txt) maby_target_gui_log(out, txt);
    logModel = log;
    if ~isempty(outModel)
        logModel = @(txt) maby_target_gui_log(outModel, txt);
    end

    try
        maby_target_run(action, dd.Value, mdl, log, logModel);
        status.Text = sprintf('%s %s fertig', action, dd.Value);
    catch err
        log(sprintf('FEHLER: %s', err.message));
        status.Text = sprintf('%s %s fehlgeschlagen', action, dd.Value);
        uialert(fig, err.message, 'MABY');
    end

    if isvalid(btn)
        btn.Enable = 'on';
        dd.Enable = 'on';
    end

end

function maby_target_gui_log(out, txt)

    if ~isvalid(out)
        return;
    end

    lines = splitlines(string(txt));
    if ~isempty(lines) && lines(end) == ""
        lines(end) = [];
    end

    val = string(out.Value);
    if isscalar(val) && val == ""
        val = strings(0, 1);
    end

    out.Value = cellstr([val; lines]);
    scroll(out, 'bottom');
    drawnow limitrate;

end
