// Set A5, disassemble the loaded jump-table slots and create functions at their JMP targets.
// Argument: path to reports/segments.tsv, written by tools/build_ghidra_image.py:
//   a5    <address>
//   range <first> <last>        first and last address of the code segments
//   entry <slot> <jmp> <target> slot holds [segment][4E F9][target]; jmp is slot+2
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.lang.Register;
import java.math.BigInteger;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.List;

public class Seed68k extends GhidraScript {
    @Override
    public void run() throws Exception {
        List<String> lines = Files.readAllLines(Paths.get(getScriptArgs()[0]));
        long a5 = 0;
        long lo = Long.MAX_VALUE;
        long hi = Long.MIN_VALUE;
        for (String line : lines) {
            String[] field = line.split("\t");
            if (field[0].equals("a5")) {
                a5 = Long.decode(field[1]);
            } else if (field[0].equals("range")) {
                lo = Math.min(lo, Long.decode(field[1]));
                hi = Math.max(hi, Long.decode(field[2]));
            }
        }
        Register register = currentProgram.getProgramContext().getRegister("A5");
        currentProgram.getProgramContext().setValue(register, toAddr(lo), toAddr(hi), BigInteger.valueOf(a5));

        int created = 0;
        int unresolved = 0;
        for (String line : lines) {
            String[] field = line.split("\t");
            if (!field[0].equals("entry")) {
                continue;
            }
            Address slot = toAddr(Long.decode(field[1]));
            disassemble(slot);
            Address jmp = toAddr(Long.decode(field[2]));
            disassemble(jmp);
            if (getFunctionAt(jmp) == null && createFunction(jmp, null) != null) {
                created++;
            }
            if (field[3].equals("-")) {
                unresolved++;
                continue;
            }
            Address target = toAddr(Long.decode(field[3]));
            disassemble(target);
            if (getFunctionAt(target) == null && createFunction(target, null) != null) {
                created++;
            }
        }
        analyzeAll(currentProgram);
        println("Seed68k: A5=" + Long.toHexString(a5) + " over " + Long.toHexString(lo) + ".." + Long.toHexString(hi)
                + ", functions created: " + created + ", entries without a loaded segment: " + unresolved);
    }
}
