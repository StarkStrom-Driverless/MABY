function mdl = maby_toolstrip_model(cbinfo)

    mdl = 'model';

    try
        mdl = cbinfo.model.Name;
    catch
        try
            mdl = bdroot;
        catch
        end
    end

end
