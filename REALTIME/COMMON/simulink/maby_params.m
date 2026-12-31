function maby_params()

    p = maby_project();
    if ~isfile(p.params)
        warning('maby_params:file', 'Keine Parameterdatei: %s', p.params);
        return;
    end
    evalin('base', sprintf('run(''%s'');', strrep(p.params, '''', '''''')));

end
