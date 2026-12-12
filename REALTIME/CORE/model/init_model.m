function init_model(mdl)

    if nargin < 1 || isempty(mdl)
        mdl = 'model';
    end

    here = fileparts(mfilename('fullpath'));

    root = fileparts(fileparts(here));
    addpath(here);
    genDir = fullfile(root, '_BUILD', 'gen', 'simulink');
    if exist(genDir, 'dir')
        libs = dir(genDir);
        libs = libs([libs.isdir] & ~startsWith({libs.name}, '.'));
        for k = 1:numel(libs)
            addpath(fullfile(genDir, libs(k).name));
        end
    end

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
    set_param(mdl, 'ProdEqTarget', 'on');
    set_param(mdl, 'PortableWordSizes', 'on');
    set_param(mdl, 'PostLoadFcn', 'addpath(fileparts(get_param(bdroot, ''FileName''))); model_open(bdroot);');
    save_system(mdl);

end
