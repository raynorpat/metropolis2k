// Read-only direct-reference inventory for caller-supplied preferred-base addresses.
// Args: <ignored output directory> <hex-address ...>. Direct references are not a transitive inventory.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Set;
import java.util.TreeSet;

public class SurveyWin32References extends GhidraScript {
    @Override
    public void run() throws Exception {
        if (!"4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0"
                .equalsIgnoreCase(currentProgram.getExecutableSHA256()))
            throw new IllegalStateException("Expected pinned original Win95 executable");
        String[] args = getScriptArgs();
        if (args.length < 2) throw new IllegalArgumentException("Expected output directory and addresses");
        Path out = Paths.get(args[0]);
        Files.createDirectories(out);
        Set<String> functions = new TreeSet<>();
        int count = 0;
        try (PrintWriter writer = new PrintWriter(Files.newBufferedWriter(out.resolve("references.tsv")))) {
            writer.println("target\tsite\tfunction\treference_type\tinstruction");
            for (int index = 1; index < args.length; ++index) {
                Address target = toAddr(Long.parseLong(args[index].replaceFirst("^0[xX]", ""), 16));
                ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(target);
                while (refs.hasNext()) {
                    Reference reference = refs.next();
                    Address site = reference.getFromAddress();
                    Instruction instruction = getInstructionContaining(site);
                    Function function = getFunctionContaining(site);
                    String entry = function == null ? "unattributed" : function.getEntryPoint().toString();
                    if (function != null) functions.add(entry);
                    writer.println(target + "\t" + site + "\t" + entry + "\t"
                        + reference.getReferenceType() + "\t"
                        + (instruction == null ? "data-or-undefined" : instruction.toString()));
                    ++count;
                }
            }
        }
        Files.write(out.resolve("functions.txt"), functions);
        println("Exported " + count + " direct references in " + functions.size() + " attributed functions");
    }
}
