// Smoke test for the MacTrap language: decompile a function containing atrapm.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;

public class SmokeMacTrap extends GhidraScript {
    @Override
    public void run() throws Exception {
        Address start = currentProgram.getMinAddress();
        disassemble(start);

        boolean hasTrap = false;
        InstructionIterator it = currentProgram.getListing().getInstructions(true);
        while (it.hasNext()) {
            Instruction insn = it.next();
            if ("atrapm".equals(insn.getMnemonicString())) {
                hasTrap = true;
                println("atrapm at " + insn.getAddress());
            }
        }
        if (!hasTrap) {
            throw new AssertionError("SMOKE FAIL: no atrapm instruction found");
        }

        Function func = getFunctionAt(start);
        if (func == null) {
            func = createFunction(start, null);
        }
        if (func == null) {
            throw new AssertionError("SMOKE FAIL: could not create function at " + start);
        }
        println("function: " + func.getName() + " @ " + func.getEntryPoint());

        DecompInterface decomp = new DecompInterface();
        decomp.openProgram(currentProgram);
        DecompileResults res = decomp.decompileFunction(func, 120, monitor);
        if (!res.decompileCompleted()) {
            throw new AssertionError("SMOKE FAIL: decompiler error: " + res.getErrorMessage());
        }
        String c = res.getDecompiledFunction().getC();
        println("---- decompiled C ----");
        println(c);
        println("---- end decompiled C ----");

        if (c.contains("Unimplemented") || c.contains("halt_unimplemented")) {
            throw new AssertionError("SMOKE FAIL: decompiled C still contains an unimplemented trap");
        }
        if (!c.contains("macTrapWord")) {
            throw new AssertionError("SMOKE FAIL: decompiled C lacks the macTrapWord trap call");
        }
        println("SMOKE PASS: atrapm decompiled with macTrapWord call");
        decomp.dispose();
    }
}
