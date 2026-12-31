function model_open(~)

    if isempty(getappdata(0, 'maby_project')) || isempty(maby_board())
        warning('model_open:project', ['Keine MABY-Libs im Pfad, die MABY-Bloecke sind nicht verlinkt. ' ...
            'Im Projektordner "maby --init <board>" ausfuehren']);
    end

end
