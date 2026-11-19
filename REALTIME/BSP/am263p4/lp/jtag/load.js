const [ccxml, ...images] = process.argv.slice(3);

const ds = initScripting();
ds.setScriptingTimeout(120000);
ds.configure(ccxml);

const master = ds.openSession(/Cortex_R5_0$/);
master.target.connect();

const loads = images.map((arg) => {
    const [core, file] = arg.split("=");
    const session = core === "Cortex_R5_0" ? master : ds.openSession(new RegExp(core + "$"));
    if (!session.target.isConnected()) {
        session.target.connect();
    }
    if (!session.target.isHalted()) {
        session.target.halt();
    }
    console.log(`${core}: loading ${file}`);
    session.memory.loadProgram(file);
    return { core, session };
});

for (const { core, session } of loads.reverse()) {
    console.log(`${core}: run`);
    session.target.run(false);
}

for (const { session } of loads) {
    session.target.disconnect();
}
if (master.target.isConnected()) {
    master.target.disconnect();
}

ds.shutdown();
