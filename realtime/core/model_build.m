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

    % S-Function libs are (re)built in this session, MATLAB starts only once
    addpath(fullfile(fileparts(here), 'simulink'));
    build_libs();
    load_system(mdl);
    slbuild(mdl);

end
