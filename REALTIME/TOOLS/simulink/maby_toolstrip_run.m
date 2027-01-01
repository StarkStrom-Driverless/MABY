function maby_toolstrip_run(action)

    if ~isempty(getappdata(0, 'maby_busy'))
        maby_log('MABY: Es laeuft schon ein Build oder Flash');
        return;
    end
    setappdata(0, 'maby_busy', true);
    idle = onCleanup(@() setappdata(0, 'maby_busy', []));

    names = struct('build', 'Build', 'full', 'Full-Build', 'buildflash', 'Build + Flash', 'flash', 'Flash');
    target = getappdata(0, 'maby_target');

    if isempty(maby_log_figure())
        commandwindow;
    end

    try
        p = maby_project();
        maby_log(sprintf('\n===== MABY %s: %s =====', names.(action), target));
        t = tic;
        maby_target_run(action, target, p.mdl);
        maby_log(sprintf('===== MABY %s: %s fertig (%.0f s) =====', names.(action), target, toc(t)));
    catch err
        maby_log(sprintf('FEHLER: %s', err.message), true);
        maby_log(sprintf('===== MABY %s: %s fehlgeschlagen =====', names.(action), target), true);
    end

end
