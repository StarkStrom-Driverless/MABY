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

    % S-Function libs are (re)built in this session, MATLAB starts only once
    addpath(here);
    addpath(fullfile(fileparts(core), 'simulink'));
    build_libs();
    load_system(mdl);
    slbuild(mdl);

end
