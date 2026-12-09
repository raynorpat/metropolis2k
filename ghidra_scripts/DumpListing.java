// Print the first N instructions of the program.  Argument: N
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.InstructionIterator;

public class DumpListing extends GhidraScript {
    @Override
    public void run() throws Exception {
        int n = Integer.parseInt(getScriptArgs()[0]);
        disassemble(currentProgram.getMinAddress());
        InstructionIterator it = currentProgram.getListing().getInstructions(true);
        while (it.hasNext() && n-- > 0) {
            println(it.next().toString());
        }
    }
}
