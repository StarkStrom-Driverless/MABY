function [names, values] = maby_pin_map(jsonFile, fields)

    entries = jsondecode(fileread(jsonFile));
    if isempty(entries)
        error('%s contains no entries.', jsonFile);
    end
    if iscell(entries)
        entries = [entries{:}];
    end

    names = {entries.name};
    if numel(unique(names)) ~= numel(names)
        error('%s contains duplicate names.', jsonFile);
    end

    values = zeros(numel(entries), numel(fields));
    for f = 1:numel(fields)
        if ~isfield(entries, fields{f})
            error('%s: field "%s" missing.', jsonFile, fields{f});
        end
        v = [entries.(fields{f})];
        if numel(v) ~= numel(entries) || any(v < 0 | v > 255 | v ~= fix(v))
            error('%s: "%s" must be an integer between 0 and 255 in every entry.', jsonFile, fields{f});
        end
        values(:, f) = v(:);
    end

end
