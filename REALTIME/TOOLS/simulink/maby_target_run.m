function maby_target_run(action, target, mdl)

    if nargin < 3 || isempty(mdl)
        mdl = 'model';
    end
    if ~any(strcmp(action, {'build', 'full', 'buildflash', 'flash'}))
        error('maby_target_run:action', 'Unbekannte Aktion %s', action);
    end

    [targets, boards] = maby_target_list();
    board = boards(strcmp(targets, target));
    if isempty(board)
        error('maby_target_run:target', 'Target ''%s'' unbekannt, vorhanden: %s', target, strjoin(targets, ', '));
    end
    board = board{1};
    tgtsys = extractBefore(target, '/');
    p = maby_project();
    buildDir = fullfile(p.build, target);
    isBoard = strcmp(tgtsys, 'am263p4');
    flash = any(strcmp(action, {'buildflash', 'flash'}));

    if flash && ~isBoard
        error('maby_target_run:flash', 'Flashen gibt es nur fuer am263p4, ausgewaehlt ist %s', target);
    end
    if strcmp(action, 'flash')
        if ~isfile(fullfile(buildDir, 'CMakeCache.txt'))
            error('maby_target_run:flash', 'Kein Build fuer %s vorhanden - zuerst Build ausfuehren', target);
        end
    else
        if ~isfile(fullfile(p.root, 'CMakeLists.txt'))
            error('maby_target_run:cmake', 'CMakeLists.txt fehlt in %s - "maby --create" legt sie an', p.root);
        end
        if strcmp(action, 'full')
            maby_target_clear(p, target, board, mdl);
        end
        maby_target_model(mdl, board);
        maby_target_cmd(sprintf('cmake -S "%s" -B "%s" -DTGTSYS=%s -DMDL=%s', p.root, buildDir, tgtsys, mdl));
        maby_target_make(buildDir, '');
        if isBoard
            maby_target_make(buildDir, 'am263p4-image');
        end
    end
    if flash
        maby_target_make(buildDir, 'am263p4-jtag-update');
    end

end

function maby_target_clear(p, target, board, mdl)

    genDir = maby_board_dir(board);
    dirs = {fullfile(p.build, target), fullfile(genDir, [mdl '_ert_rtw']), fullfile(genDir, 'slprj')};
    for k = 1:numel(dirs)
        if isfolder(dirs{k})
            maby_log(sprintf('MABY: loesche %s', dirs{k}));
            rmdir(dirs{k}, 's');
        end
    end
    maby_target_rm({fullfile(genDir, [mdl '.slxc'])});

end

function maby_target_model(mdl, board)

    maby_log(sprintf('MABY: model_build(''%s'', ''%s'')', mdl, board));
    if isempty(maby_log_figure())
        model_build(mdl, board);
        return;
    end

    buildErr = [];
    txt = evalc('try, model_build(mdl, board); catch buildErr, end');
    maby_log(maby_target_clean(txt));
    if ~isempty(buildErr)
        rethrow(buildErr);
    end

end

function maby_target_make(buildDir, name)

    cmd = sprintf('cmake --build "%s" --parallel %d', buildDir, maxNumCompThreads);
    if ~isempty(name)
        cmd = sprintf('%s --target %s', cmd, name);
    end
    maby_target_cmd(cmd);

end

function maby_target_cmd(cmd)

    maby_log(sprintf('MABY: %s', cmd));

    base = tempname;
    script = [base '.sh'];
    out = [base '.log'];
    rcFile = [base '.rc'];
    cleanup = onCleanup(@() maby_target_rm({script, out, rcFile}));

    fid = fopen(script, 'w');
    fprintf(fid, '%s\n', cmd);
    fclose(fid);

    system(sprintf('(env -u LD_LIBRARY_PATH bash "%s" > "%s" 2>&1; echo $? > "%s.tmp"; mv "%s.tmp" "%s") &', ...
        script, out, rcFile, rcFile, rcFile));

    pos = 0;
    rest = '';
    while true
        done = isfile(rcFile);
        [txt, pos] = maby_target_read(out, pos);
        txt = [rest txt];
        nl = find(txt == newline, 1, 'last');
        if isempty(nl)
            rest = txt;
        else
            maby_log(txt(1:nl - 1));
            rest = txt(nl + 1:end);
        end
        if done
            break;
        end
        pause(0.2);
    end
    if ~isempty(rest)
        maby_log(rest);
    end

    rc = str2double(fileread(rcFile));
    if rc ~= 0
        error('maby_target_run:cmd', 'Fehlgeschlagen (rc=%d): %s', rc, cmd);
    end

end

function [txt, pos] = maby_target_read(file, pos)

    txt = '';
    fid = fopen(file, 'r');
    if fid < 0
        return;
    end
    fseek(fid, pos, 'bof');
    txt = native2unicode(fread(fid, [1 inf], '*uint8'), 'UTF-8');
    pos = ftell(fid);
    fclose(fid);

end

function maby_target_rm(files)

    for k = 1:numel(files)
        if isfile(files{k})
            delete(files{k});
        end
    end

end

function txt = maby_target_clean(txt)

    txt = regexprep(txt, '<a\s[^>]*>', '');
    txt = strrep(txt, '</a>', '');
    txt = strrep(txt, ['[' char(8)], '');
    txt = strrep(txt, [']' char(8)], '');
    txt = strrep(txt, char(8), '');

end
