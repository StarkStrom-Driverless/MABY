function maby_toolstrip()

    here = fileparts(mfilename('fullpath'));
    addpath(here);

    if ~isfile(fullfile(here, 'resources', 'sl_toolstrip_plugins.json'))
        old = cd(here);
        back = onCleanup(@() cd(old));
        try
            slCreateToolstripComponent('maby');
        catch err
            warning('maby_toolstrip:create', 'Toolstrip-Komponente konnte nicht angelegt werden: %s', err.message);
        end
        clear back;
    end

    slReloadToolstripConfig;

end
