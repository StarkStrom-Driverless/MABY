function build_libs(target)

    if nargin < 1
        target = 'am263p4/lp';
    end

    here   = fileparts(mfilename('fullpath'));
    root   = fileparts(fileparts(here));
    genDir = fullfile(root, '_BUILD', 'gen', 'simulink');

    cmd = sprintf('env -u LD_LIBRARY_PATH python3 "%s" --target "%s"', fullfile(here, 'gen.py'), target);
    if system(cmd) ~= 0
        error('gen.py fehlgeschlagen (target %s)', target);
    end

    old = [{genDir}, fullfile(here, {'input', 'output', 'adc', 'pwm'})];
    for k = 1:numel(old)
        if contains([pathsep path pathsep], [pathsep old{k} pathsep])
            rmpath(old{k});
        end
    end

    libs = {
        'output', 'build_maby_output_lib'
        'input',  'build_maby_input_lib'
        'adc',    'build_maby_adc_lib'
        'pwm',    'build_maby_pwm_lib'
        'can',    'build_maby_can_lib'
        'eth',    'build_maby_eth_lib'
    };

    for k = 1:size(libs, 1)
        libDir = fullfile(genDir, libs{k, 1});
        if exist(fullfile(libDir, [libs{k, 2} '.m']), 'file')
            addpath(libDir);
            feval(libs{k, 2});
        end
    end

    disp('Build lib -> Refresh Lib-Browser in simulink!');

end
