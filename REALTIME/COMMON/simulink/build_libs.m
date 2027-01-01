function build_libs(target, update)
% build_libs(target)         Build the Simulink block libraries of the loaded project for a board,
%                            e.g. build_libs('am263p4/maby_lp'), and put them on the path.
% build_libs(target, true)   Only build the blocks that changed or are new, delete those that are gone.

    here = fileparts(mfilename('fullpath'));
    addpath(here);

    if nargin < 1 || isempty(target)
        [~, boards] = maby_board_dir();
        error('build_libs:board', 'Board fehlt, vorhanden: %s\nBeispiel: build_libs(''%s'')', strjoin(boards, ', '), boards{end});
    end
    if nargin < 2
        update = false;
    end
    p = maby_project();
    board = maby_board_parse(target);

    genDir = fullfile(maby_board_dir(board), 'simulink');
    fprintf('\n===== build_libs: Board %s =====\n\n', board);

    maby_board_unload();
    if ~update
        old = dir(fullfile(genDir, '*', '*.slx'));
        for k = 1:numel(old)
            delete(fullfile(old(k).folder, old(k).name));
        end
    end

    cmd = sprintf('env -u LD_LIBRARY_PATH python3 "%s" --project "%s" --build "%s" --target "%s"', ...
        fullfile(here, 'gen.py'), p.json, p.build, board);
    if system(cmd) ~= 0
        error('gen.py fehlgeschlagen (Board %s)', board);
    end

    libs = {
        'output', 'build_maby_output_lib'
        'input',  'build_maby_input_lib'
        'adc',    'build_maby_adc_lib'
        'pwm',    'build_maby_pwm_lib'
        'tim',    'build_maby_tim_lib'
        'can',    'build_maby_can_lib'
        'eth',    'build_maby_eth_lib'
    };

    for k = 1:size(libs, 1)
        libDir = fullfile(genDir, libs{k, 1});
        if exist(fullfile(libDir, [libs{k, 2} '.m']), 'file')
            addpath(libDir);
            feval(libs{k, 2}, update);
        end
    end

    maby_board_unload();
    maby_board(target);
    disp('Build lib -> Refresh Lib-Browser in simulink!');

end
