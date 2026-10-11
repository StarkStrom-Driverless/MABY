function build_libs()

    here = fileparts(mfilename('fullpath'));

    libs = {
        fullfile(here, 'drivers', 'output'), 'build_maby_output_lib'
        fullfile(here, 'drivers', 'input'),  'build_maby_input_lib'
    };

    for k = 1:size(libs, 1)
        addpath(libs{k, 1});
        feval(libs{k, 2});
    end

    disp('Build lib -> Refresh Lib-Browser in simulink!');

end
