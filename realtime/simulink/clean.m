function clean()

    here = fileparts(mfilename('fullpath'));

    builds = dir(fullfile(here, '**', 'build_*_lib.m'));
    libDirs = unique({builds.folder});

    for k = 1:numel(libDirs)
        libs = dir(fullfile(libDirs{k}, '*.slx'));
        for j = 1:numel(libs)
            [~, name] = fileparts(libs(j).name);
            if bdIsLoaded(name)
                close_system(name, 0);
            end
        end
    end
    clear mex;

    for k = 1:numel(libDirs)
        delete_files(libDirs{k}, {'*_sfcn.c', '*_sfcn.tlc', '*.mex*', 'rtwmakecfg.m', '*.slx'});
        rmpath_if(libDirs{k});
    end

    delete_files(here, {fullfile('**', '*.slxc'), fullfile('**', '*.autosave'), fullfile('**', '*.asv')});

    dirs = dir(fullfile(here, '**'));
    dirs = dirs([dirs.isdir]);
    names = {dirs.name};
    dirs = dirs(strcmp(names, 'slprj') | endsWith(names, {'_ert_rtw', '_grt_rtw'}));
    dirs = unique(fullfile({dirs.folder}, {dirs.name}));
    for k = 1:numel(dirs)
        rmdir_if(dirs{k});
    end
    rmdir_if(fullfile(here, 'build'));

    disp('Generated files deleted.');

end

function delete_files(folder, patterns)
    for k = 1:numel(patterns)
        files = dir(fullfile(folder, patterns{k}));
        files = files(~[files.isdir]);
        for j = 1:numel(files)
            f = fullfile(files(j).folder, files(j).name);
            delete(f);
            fprintf('  geloescht: %s\n', f);
        end
    end
end

function rmdir_if(folder)
    if exist(folder, 'dir')
        rmdir(folder, 's');
        fprintf('  deleted: %s%s\n', folder, filesep);
    end
end

function rmpath_if(folder)
    if contains([pathsep path pathsep], [pathsep folder pathsep])
        rmpath(folder);
    end
end
