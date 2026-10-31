function model_build(mdl)

    if nargin < 1
        mdl = 'model';
    end

    here   = fileparts(mfilename('fullpath'));
    root   = fileparts(fileparts(here));
    outDir = fullfile(root, '_BUILD');
    if ~exist(outDir, 'dir')
        mkdir(outDir);
    end

    altCode  = Simulink.fileGenControl('get', 'CodeGenFolder');
    altCache = Simulink.fileGenControl('get', 'CacheFolder');
    guard = onCleanup(@() Simulink.fileGenControl('set', ...
        'CodeGenFolder', altCode, 'CacheFolder', altCache));
    Simulink.fileGenControl('set', 'CodeGenFolder', outDir, 'CacheFolder', outDir);

    simulink = fullfile(root, 'COMMON', 'simulink');
    addpath(here);
    addpath(fullfile(simulink, 'output'));
    addpath(fullfile(simulink, 'input'));
    addpath(fullfile(simulink, 'adc'));
    addpath(fullfile(simulink, 'pwm'));
    canDir = fullfile(root, '_BUILD', 'gen', 'simulink');
    if exist(canDir, 'dir')
        addpath(canDir);
    end
    load_system(mdl);
    slbuild(mdl);

end
