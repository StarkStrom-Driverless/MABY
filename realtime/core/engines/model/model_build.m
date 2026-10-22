function model_build(mdl)

    here   = fileparts(mfilename('fullpath'));
    core   = fileparts(fileparts(here));
    outDir = fullfile(core, 'build');
    if ~exist(outDir, 'dir')
        mkdir(outDir);
    end

    altCode  = Simulink.fileGenControl('get', 'CodeGenFolder');
    altCache = Simulink.fileGenControl('get', 'CacheFolder');
    guard = onCleanup(@() Simulink.fileGenControl('set', ...
        'CodeGenFolder', altCode, 'CacheFolder', altCache));
    Simulink.fileGenControl('set', 'CodeGenFolder', outDir, 'CacheFolder', outDir);

    simulink = fullfile(fileparts(core), 'simulink');
    addpath(here);
    addpath(fullfile(simulink, 'output'));
    addpath(fullfile(simulink, 'input'));
    addpath(fullfile(simulink, 'adc'));
    addpath(fullfile(simulink, 'pwm'));
    load_system(mdl);
    slbuild(mdl);

end
