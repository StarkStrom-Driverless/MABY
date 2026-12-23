const fs = require("fs");

const [ccxml, , mode, ...args] = process.argv.slice(3);

const FSS_BOOT_CONFIG_MASK = 0x50D00840n;
const FSS_BOOT_CONFIG_SEG = 0x50D00844n;
const TOP_RCM_WARM_RESET_REQ = 0x53200008n;
const BOOTINFO_VECTOR_WORDS = 32;

const flashSettings = {
    FlashBoardType: "LP",   // Flash sitzt auf dem LaunchPad, unabhaengig vom Board-Ordner
    EraseActionChoice: "Erase specific flash blocks",
};

const ds = initScripting();
ds.setScriptingTimeout(600000);
ds.configure(ccxml);

const session = ds.openSession(/Cortex_R5_0$/);
for (const [id, value] of Object.entries(flashSettings)) {
    session.settings.set(id, value);
}

session.target.connect();
if (!session.target.isHalted()) {
    session.target.halt();
}

for (const s of session.settings.getDetailedSettings()) {
    if (s.id in flashSettings) {
        console.log(`setting ${s.id} = ${s.value} (allowed: ${JSON.stringify(s.allowedValues)})`);
        if (s.value !== flashSettings[s.id]) {
            throw new Error(`flash setting ${s.id} is "${s.value}", expected "${flashSettings[s.id]}"`);
        }
    }
}

function write(file, addr) {
    console.log(`flash: ${file} -> ${addr}`);
    session.memory.loadBinaryProgram(file, BigInt(addr));
}

function hex(v) {
    return `0x${v.toString(16).padStart(8, "0")}`;
}

function activeRegion(bootinfoAddr, bootinfoRef) {
    const mask = session.memory.readOne(FSS_BOOT_CONFIG_MASK, 32);
    const seg = session.memory.readOne(FSS_BOOT_CONFIG_SEG, 32);
    console.log(`FSS BOOT_CONFIG_MASK = ${hex(mask)}, BOOT_CONFIG_SEG = ${hex(seg)}`);
    if (mask !== 0n) {
        const region = seg !== 0n ? "B" : "A";
        console.log(`active region: ${region} (FSS remap of the running image)`);
        return region;
    }

    let words;
    try {
        words = session.memory.read(BigInt(bootinfoAddr), BOOTINFO_VECTOR_WORDS + 1, 32);
    } catch (e) {
        throw new Error(`cannot read bootinfo at ${bootinfoAddr} (${e.message}), boot the board in OSPI mode first`);
    }

    const ref = fs.readFileSync(bootinfoRef);
    for (let i = 0; i < BOOTINFO_VECTOR_WORDS; i++) {
        if (words[i] !== BigInt(ref.readUInt32LE(4 * i))) {
            console.log(`bootinfo read: ${words.slice(0, 4).map(hex).join(" ")} ...`);
            throw new Error(`bootinfo at ${bootinfoAddr} is not readable (PHY tuning pattern missing), boot the board in OSPI mode first`);
        }
    }

    const region = words[BOOTINFO_VECTOR_WORDS] === 1n ? "B" : "A";
    console.log(`active region: ${region} (bootinfo)`);
    return region;
}

function update(mcelf, addrA, addrB, bootinfoA, bootinfoB, bootinfoAddr) {
    const active = activeRegion(bootinfoAddr, bootinfoA);
    const target = active === "A" ? "B" : "A";
    console.log(`update region: ${target}`);

    session.memory.write(FSS_BOOT_CONFIG_SEG, 0, 32);
    session.memory.write(FSS_BOOT_CONFIG_MASK, 0, 32);

    write(mcelf, target === "A" ? addrA : addrB);
    write(target === "A" ? bootinfoA : bootinfoB, bootinfoAddr);

    console.log(`reset: next boot starts region ${target} (power cycle if SW1 is on DEVBOOT)`);
    try {
        session.memory.write(TOP_RCM_WARM_RESET_REQ, 0, 32);
    } catch (e) {
        console.log(`reset: ${e.message}`);
    }
}

if (mode === "write") {
    for (const arg of args) {
        const at = arg.lastIndexOf("@");
        write(arg.slice(0, at), arg.slice(at + 1));
    }
    session.target.disconnect();
} else if (mode === "update") {
    update(...args);
} else {
    throw new Error(`unknown mode "${mode}", expected write or update`);
}

try {
    ds.shutdown();
} catch (e) {
    if (mode !== "update") {
        throw e;
    }
}
