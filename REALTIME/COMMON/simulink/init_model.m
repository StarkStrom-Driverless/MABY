function init_model()

    p = maby_project();
    mdl = p.mdl;

    if ~bdIsLoaded(mdl)
        if isfile(p.model)
            load_system(p.model);
        else
            new_system(mdl);
            save_system(mdl, p.model);
            fprintf('Neues Modell: %s\n', p.model);
        end
    end

    set_param(mdl, 'SolverType', 'Fixed-step');
    set_param(mdl, 'Solver', 'ode1');
    set_param(mdl, 'FixedStep', '0.002');
    set_param(mdl, 'SystemTargetFile', 'ert.tlc');
    set_param(mdl, 'TargetLang', 'C');
    set_param(mdl, 'GenCodeOnly', 'on');
    set_param(mdl, 'GenerateSampleERTMain', 'off');
    set_param(mdl, 'SupportContinuousTime', 'on');
    set_param(mdl, 'ProdEqTarget', 'on');
    set_param(mdl, 'PortableWordSizes', 'on');
    set_param(mdl, 'PostLoadFcn', ['if exist(''model_open'', ''file''), model_open(); ' ...
        'else, warning(''MABY:project'', ''Im Projektordner "maby --init <board>" ausfuehren''); end']);
    save_system(mdl);

end
