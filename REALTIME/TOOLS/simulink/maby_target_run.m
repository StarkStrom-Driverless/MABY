function maby_target_run(action, target, mdl, log, logModel)

    if nargin < 3 || isempty(mdl)
        mdl = 'model';
    end
    if nargin < 4 || isempty(log)
        log = @(txt) fprintf('%s\n', txt);
    end
    if nargin < 5 || isempty(logModel)
        logModel = log;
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

    switch action
        case 'build'
            if ~isfile(fullfile(p.root, 'CMakeLists.txt'))
                error('maby_target_run:cmake', 'CMakeLists.txt fehlt in %s - "maby --create" legt sie an', p.root);
            end
            logModel(sprintf('MABY: model_build(''%s'', ''%s'')', mdl, board));
            buildErr = [];
            txt = evalc('try, model_build(mdl, board); catch buildErr, end');
            logModel(maby_target_clean(txt));
            if ~isempty(buildErr)
                logModel(sprintf('FEHLER: %s', maby_target_clean(buildErr.message)));
                rethrow(buildErr);
            end

            maby_target_cmd(log, sprintf('cmake -S "%s" -B "%s" -DTGTSYS=%s -DMDL=%s', p.root, buildDir, tgtsys, mdl));
            maby_target_cmd(log, sprintf('cmake --build "%s"', buildDir));

            if strcmp(tgtsys, 'am263p4')
                maby_target_cmd(log, sprintf('cmake --build "%s" --target am263p4-image', buildDir));
            end

        case 'flash'
            if ~strcmp(tgtsys, 'am263p4')
                return;
            end
            if ~isfile(fullfile(buildDir, 'CMakeCache.txt'))
                error('maby_target_run:flash', 'Kein Build fuer %s vorhanden - zuerst Build ausfuehren', target);
            end
            maby_target_cmd(log, sprintf('cmake --build "%s" --target am263p4-jtag-update', buildDir));

        otherwise
            error('maby_target_run:action', 'Unbekannte Aktion %s', action);
    end

end

function maby_target_cmd(log, cmd)

    log(sprintf('MABY: %s', cmd));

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
            log(txt(1:nl - 1));
            rest = txt(nl + 1:end);
        end
        if done
            break;
        end
        pause(0.2);
    end
    if ~isempty(rest)
        log(rest);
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
