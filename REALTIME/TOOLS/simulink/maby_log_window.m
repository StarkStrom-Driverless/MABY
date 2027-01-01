function maby_log_window()

    fig = maby_log_figure();
    if ~isempty(fig)
        figure(fig(1));
        return;
    end

    fig = uifigure('Name', 'MABY Log', 'Tag', 'maby_log', 'Position', [100 100 900 600]);
    movegui(fig, 'center');
    grid = uigridlayout(fig, [2 2]);
    grid.RowHeight = {'1x', 'fit'};
    grid.ColumnWidth = {'1x', 'fit'};

    area = uitextarea(grid, 'Editable', 'off', 'FontName', 'Monospaced', 'Value', {''});
    area.Layout.Column = [1 2];
    btn = uibutton(grid, 'Text', 'Leeren', 'ButtonPushedFcn', @(~, ~) set(area, 'Value', {''}));
    btn.Layout.Row = 2;
    btn.Layout.Column = 2;

    fig.UserData = area;

end
