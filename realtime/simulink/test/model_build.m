function model_build(mdl)

    here   = fileparts(mfilename('fullpath'));
    outDir = fullfile(here, 'build');
    if ~exist(outDir, 'dir')
        mkdir(outDir);
    end

    altCode  = Simulink.fileGenControl('get', 'CodeGenFolder');
    altCache = Simulink.fileGenControl('get', 'CacheFolder');
    guard = onCleanup(@() Simulink.fileGenControl('set', ...
        'CodeGenFolder', altCode, 'CacheFolder', altCache));
    Simulink.fileGenControl('set', 'CodeGenFolder', outDir, 'CacheFolder', outDir);

    addpath(fullfile(fileparts(here), 'drivers', 'output'));
    addpath(fullfile(fileparts(here), 'drivers', 'input'));
    load_system(mdl);
    slbuild(mdl);

end
