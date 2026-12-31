function [action, board] = maby_dialog(p, action, board)

    if ~usejava('desktop')
        error('maby:dialog', 'Ohne MATLAB-Oberflaeche Aktion und Board angeben, z.B. maby --build %s', p.boards{1});
    end
    if isempty(action)
        action = 'init';
        if ~isfile(p.json) || ~isfile(p.model)
            action = 'create';
        end
    end
    if isempty(board)
        board = p.boards{1};
    end

    items = {
        'Create - alles anlegen und alle Libs bauen'
        'Update - nur geaenderte Libs bauen'
        'Init - Projekt laden und oeffnen'
        'Build - Modellcode bauen'};

    fig = uifigure('Name', 'MABY', 'Position', [100 100 460 200], 'Resize', 'off');
    movegui(fig, 'center');
    grid = uigridlayout(fig, [4 3]);
    grid.RowHeight = {'fit', 'fit', 'fit', 'fit'};
    grid.ColumnWidth = {'fit', '1x', 'fit'};

    lbl = uilabel(grid, 'Text', p.root);
    lbl.Layout.Column = [1 3];

    lbl = uilabel(grid, 'Text', 'Aktion:');
    lbl.Layout.Row = 2;
    lbl.Layout.Column = 1;
    ddAction = uidropdown(grid, 'Items', items, 'ItemsData', {'create', 'update', 'init', 'build'}, 'Value', action);
    ddAction.Layout.Row = 2;
    ddAction.Layout.Column = [2 3];

    lbl = uilabel(grid, 'Text', 'Board:');
    lbl.Layout.Row = 3;
    lbl.Layout.Column = 1;
    ddBoard = uidropdown(grid, 'Items', p.boards, 'Value', board);
    ddBoard.Layout.Row = 3;
    ddBoard.Layout.Column = [2 3];

    btn = uibutton(grid, 'Text', 'Abbrechen', 'ButtonPushedFcn', @(~, ~) delete(fig));
    btn.Layout.Row = 4;
    btn.Layout.Column = 1;
    btn = uibutton(grid, 'Text', 'Start', 'ButtonPushedFcn', @(~, ~) uiresume(fig));
    btn.Layout.Row = 4;
    btn.Layout.Column = 3;

    fig.CloseRequestFcn = @(~, ~) delete(fig);
    uiwait(fig);

    if ~isvalid(fig)
        action = '';
        board = '';
        return;
    end
    action = ddAction.Value;
    board = ddBoard.Value;
    delete(fig);

end
