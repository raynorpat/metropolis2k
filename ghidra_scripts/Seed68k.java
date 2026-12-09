// Set A5, disassemble the loaded jump-table slots and create functions at their JMP targets.
// Argument: path to reports/segments.tsv, written by tools/build_ghidra_image.py:
//   a5    <address>
//   range <first> <last>        first and last address of the code segments
//   entry <slot> <jmp> <target> slot holds [segment][4E F9][target]; jmp is slot+2
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.Function;
import java.math.BigInteger;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.List;

public class Seed68k extends GhidraScript {
    @Override
    public void run() throws Exception {
        List<String> lines = Files.readAllLines(Paths.get(getScriptArgs()[0]));
        long a5 = 0;
        long lo = Long.MAX_VALUE;
        long hi = Long.MIN_VALUE;
        long slotLo = Long.MAX_VALUE;
        long slotHi = Long.MIN_VALUE;
        for (String line : lines) {
            String[] field = line.split("\t");
            if (field[0].equals("a5")) {
                a5 = Long.decode(field[1]);
            } else if (field[0].equals("range")) {
                lo = Math.min(lo, Long.decode(field[1]));
                hi = Math.max(hi, Long.decode(field[2]));
            } else if (field[0].equals("entry")) {
                long slot = Long.decode(field[1]);
                slotLo = Math.min(slotLo, slot);
                slotHi = Math.max(slotHi, slot + 7);
            }
        }
        // A post-script runs after the first analysis, so cover the whole image: targets
        // that analysis resolved before A5 was known are re-examined with it in scope.
        Register register = currentProgram.getProgramContext().getRegister("A5");
        currentProgram.getProgramContext().setValue(register, currentProgram.getMinAddress(),
                currentProgram.getMaxAddress(), BigInteger.valueOf(a5));

        int before = currentProgram.getFunctionManager().getFunctionCount();
        int created = 0;
        int unresolved = 0;
        for (String line : lines) {
            String[] field = line.split("\t");
            if (!field[0].equals("entry")) {
                continue;
            }
            Address slot = toAddr(Long.decode(field[1]));
            Address jmp = toAddr(Long.decode(field[2]));
            if (getInstructionAt(jmp) == null && getFunctionAt(jmp) == null) {
                // The slot word can be claimed as data or as the start of an
                // instruction, which hides the 4E F9 at slot+2. Clear all eight
                // bytes, then disassemble the stub before the slot word.
                clearListing(slot, slot.add(7));
                disassemble(jmp);
                disassemble(slot);
            }
            currentProgram.getProgramContext().setValue(register, jmp, jmp, BigInteger.valueOf(a5));
            Address target = null;
            if (!field[3].equals("-")) {
                target = toAddr(Long.decode(field[3]));
                disassemble(target);
                currentProgram.getProgramContext().setValue(register, target, target, BigInteger.valueOf(a5));
                if (getFunctionAt(target) == null && createFunction(target, null) != null) {
                    created++;
                }
            } else {
                unresolved++;
            }
            // Create the stub after its target so Ghidra records it as a thunk.
            if (getFunctionAt(jmp) == null && createFunction(jmp, null) != null) {
                created++;
            }
        }
        analyzeAll(currentProgram);

        // Keep only the code range and the loaded jump-table slots. The builder
        // relocates jump-table calls by A5, so this normally removes nothing; it
        // guards against analysis inventing functions in the zero-filled A5 area.
        List<Function> outside = new ArrayList<>();
        for (Function function : currentProgram.getFunctionManager().getFunctions(true)) {
            long entry = function.getEntryPoint().getOffset();
            if ((entry < lo || entry > hi) && (entry < slotLo || entry > slotHi)) {
                outside.add(function);
            }
        }
        int removed = 0;
        for (Function function : outside) {
            if (currentProgram.getFunctionManager().removeFunction(function.getEntryPoint())) {
                removed++;
            }
        }
        println("Seed68k: A5=" + Long.toHexString(a5) + " over " + Long.toHexString(lo) + ".." + Long.toHexString(hi)
                + ", functions before: " + before + ", created: " + created + ", removed: " + removed
                + ", final: " + currentProgram.getFunctionManager().getFunctionCount()
                + ", entries without a loaded segment: " + unresolved);
    }
}
