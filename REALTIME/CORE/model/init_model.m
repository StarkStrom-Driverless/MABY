function init_model(mdl)

    here = fileparts(mfilename('fullpath'));

    simulink = fullfile(fileparts(fileparts(fileparts(here))), 'simulink');
    addpath(here);
    addpath(fullfile(simulink, 'output'));
    addpath(fullfile(simulink, 'input'));
    addpath(fullfile(simulink, 'adc'));
    addpath(fullfile(simulink, 'pwm'));

    if exist(mdl, 'file') == 4
        load_system(mdl);
    else
        new_system(mdl);
        save_system(mdl, fullfile(here, [mdl '.slx']));
        fprintf('Add new Model: %s\n', fullfile(here, [mdl '.slx']));
    end

    set_param(mdl, 'SolverType', 'Fixed-step');
    set_param(mdl, 'Solver', 'ode1');
    set_param(mdl, 'FixedStep', '0.002');
    set_param(mdl, 'SystemTargetFile', 'ert.tlc');
    set_param(mdl, 'TargetLang', 'C');
    set_param(mdl, 'GenCodeOnly', 'on');
    set_param(mdl, 'GenerateSampleERTMain', 'off');
    set_param(mdl, 'SupportContinuousTime', 'on');
    save_system(mdl);

end
