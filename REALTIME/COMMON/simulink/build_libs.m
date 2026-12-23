function build_libs(target)
% build_libs           Build the Simulink block libraries of the active board (without one: am263p4/lp).
% build_libs(target)   Build them for a board folder below BSP, e.g. 'am263p4/maby_lp', and make it the active board.

    here = fileparts(mfilename('fullpath'));
    addpath(here);

    if nargin < 1
        [~, buildDir] = maby_board_dir();
        file = fullfile(buildDir, 'board');
        target = 'am263p4/lp';
        if isfile(file)
            target = strtrim(fileread(file));
        end
    end
    target = char(target);

    genDir = fullfile(maby_board_dir(target), 'simulink');
    fprintf('\n===== build_libs: Board %s =====\n\n', target);

    maby_board_unload();
    old = dir(fullfile(genDir, '*', '*.slx'));
    for k = 1:numel(old)
        delete(fullfile(old(k).folder, old(k).name));
    end

    cmd = sprintf('env -u LD_LIBRARY_PATH python3 "%s" --target "%s"', fullfile(here, 'gen.py'), target);
    if system(cmd) ~= 0
        error('gen.py fehlgeschlagen (target %s)', target);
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

    maby_board(target);
    disp('Build lib -> Refresh Lib-Browser in simulink!');

end
