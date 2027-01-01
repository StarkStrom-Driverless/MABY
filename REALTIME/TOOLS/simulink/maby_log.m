function maby_log(txt, failed)

    fid = 1;
    if nargin > 1 && failed
        fid = 2;
    end
    fprintf(fid, '%s\n', txt);

    fig = maby_log_figure();
    if isempty(fig)
        return;
    end
    area = fig(1).UserData;

    lines = splitlines(string(txt));
    if ~isempty(lines) && lines(end) == ""
        lines(end) = [];
    end
    val = string(area.Value);
    if isscalar(val) && val == ""
        val = strings(0, 1);
    end

    area.Value = cellstr([val(:); lines(:)]);
    scroll(area, 'bottom');
    drawnow limitrate;

end
