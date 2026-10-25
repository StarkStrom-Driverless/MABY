function build_libs()

    here = fileparts(mfilename('fullpath'));

    libs = {
        fullfile(here, 'output'), 'build_maby_output_lib'
        fullfile(here, 'input'),  'build_maby_input_lib'
        fullfile(here, 'adc'),    'build_maby_adc_lib'
        fullfile(here, 'pwm'),    'build_maby_pwm_lib'
    };

    % generated CAN blocks: TOOLS/gen_decoder.py <dbc-dir> -o _BUILD/gen
    canDir = fullfile(fileparts(fileparts(here)), '_BUILD', 'gen', 'simulink');
    if exist(fullfile(canDir, 'build_maby_can_lib.m'), 'file')
        libs(end + 1, :) = {canDir, 'build_maby_can_lib'};
    end

    for k = 1:size(libs, 1)
        addpath(libs{k, 1});
        feval(libs{k, 2});
    end

    disp('Build lib -> Refresh Lib-Browser in simulink!');

end
