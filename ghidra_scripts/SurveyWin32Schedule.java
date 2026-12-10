// Read-only-project survey of the Win95 simulation's structural entry points.
// Args: <ignored output directory> [hex-entry ...]. Default: dispatch survey.
// Run with -readOnly -noanalysis.
// Missing functions may be defined transiently; project changes are discarded.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.Reference;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

public class SurveyWin32Schedule extends GhidraScript {
    private static final String HASH =
        "4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0";
    private static final long[] ENTRIES = {
        0x40eb0fL, 0x42727eL, 0x4091cbL, 0x463c4eL, 0x463eecL,
        0x467a2bL, 0x470b2eL, 0x458117L, 0x458250L, 0x45ad35L,
        0x45be68L, 0x429d26L, 0x449dd0L, 0x454f2eL, 0x45539dL,
        0x458959L, 0x459429L, 0x40f3dcL, 0x46f3fdL, 0x46b500L,
        0x4771c6L, 0x4353ddL, 0x40f806L, 0x45a5e2L, 0x40fe6cL,
        0x497662L, 0x40aeb7L, 0x40fe18L, 0x40fe2dL, 0x40fe42L,
        0x4076fbL, 0x45f420L, 0x45dc1eL, 0x47323cL, 0x45c7bcL,
        0x46148cL, 0x407fb7L, 0x41d0ffL, 0x40fe03L, 0x40fe57L,
        0x4623eeL, 0x4763a6L, 0x40ecb7L, 0x4273d9L, 0x46f668L,
        0x473225L
    };

    private Address resolveJump(Address address) {
        for (int depth = 0; depth < 8; ++depth) {
            Instruction instruction = getInstructionAt(address);
            if (instruction == null || !instruction.getFlowType().isJump()
                    || instruction.getFlowType().isConditional()) break;
            Address[] flows = instruction.getFlows();
            if (flows.length != 1 || flows[0].equals(address)) break;
            address = flows[0];
        }
        return address;
    }

    @Override
    public void run() throws Exception {
        if (!HASH.equalsIgnoreCase(currentProgram.getExecutableSHA256()))
            throw new IllegalStateException("Expected original Win95 simdemo.exe SHA-256");
        String[] args = getScriptArgs();
        if (args.length < 1) throw new IllegalArgumentException("Expected output directory");
        long[] entries = ENTRIES;
        if (args.length > 1) {
            entries = new long[args.length - 1];
            for (int i = 1; i < args.length; ++i)
                entries[i - 1] = Long.parseLong(args[i].replaceFirst("^0[xX]", ""), 16);
        }
        Path out = Paths.get(args[0]);
        Files.createDirectories(out.resolve("decomp"));
        Files.createDirectories(out.resolve("listing"));
        DecompInterface decompiler = new DecompInterface();
        try (PrintWriter functions = new PrintWriter(Files.newBufferedWriter(out.resolve("functions.tsv")));
             PrintWriter calls = new PrintWriter(Files.newBufferedWriter(out.resolve("calls.tsv")));
             PrintWriter data = new PrintWriter(Files.newBufferedWriter(out.resolve("data-refs.tsv")))) {
            functions.println("entry\tname\tmax_address\ttransient_definition\tdecompiled");
            calls.println("caller\tsite\traw_target\tresolved_target\tinstruction");
            data.println("caller\tsite\tdata_address\treference_type");
            for (long value : entries) {
                monitor.checkCancelled();
                Address entry = toAddr(value);
                Function function = getFunctionAt(entry);
                boolean created = false;
                if (function == null) {
                    disassemble(entry);
                    function = createFunction(entry, null);
                    created = true;
                }
                if (function == null || !function.getEntryPoint().equals(entry))
                    throw new IllegalStateException("No exact function at " + entry);
                try (PrintWriter listing = new PrintWriter(Files.newBufferedWriter(
                        out.resolve("listing").resolve(entry + ".asm")))) {
                    InstructionIterator instructions = currentProgram.getListing()
                        .getInstructions(function.getBody(), true);
                    while (instructions.hasNext()) {
                        Instruction instruction = instructions.next();
                        StringBuilder bytes = new StringBuilder();
                        for (byte valueByte : instruction.getBytes())
                            bytes.append(String.format("%02x", valueByte & 0xff));
                        listing.println(instruction.getAddress() + "\t" + bytes + "\t" + instruction);
                        if (instruction.getFlowType().isCall()) {
                            Address[] flows = instruction.getFlows();
                            if (flows.length == 0)
                                calls.println(entry + "\t" + instruction.getAddress()
                                    + "\tindirect\tindirect\t" + instruction);
                            for (Address target : flows)
                                calls.println(entry + "\t" + instruction.getAddress() + "\t"
                                    + target + "\t" + resolveJump(target) + "\t" + instruction);
                        }
                        for (Reference reference : instruction.getReferencesFrom()) {
                            Address target = reference.getToAddress();
                            MemoryBlock block = currentProgram.getMemory().getBlock(target);
                            if (block != null && !block.isExecute())
                                data.println(entry + "\t" + instruction.getAddress() + "\t"
                                    + target + "\t" + reference.getReferenceType());
                        }
                    }
                }
                // Reopen after transient definitions to refresh the decompiler's view.
                decompiler.closeProgram();
                decompiler.openProgram(currentProgram);
                DecompileResults result = decompiler.decompileFunction(function, 60, monitor);
                boolean complete = result.decompileCompleted();
                functions.println(entry + "\t" + function.getName() + "\t"
                    + function.getBody().getMaxAddress() + "\t" + created + "\t" + complete);
                if (!complete) throw new IllegalStateException("Decompile failed: " + entry);
                Files.writeString(out.resolve("decomp").resolve(entry + ".c"),
                    result.getDecompiledFunction().getC());
                println("surveyed " + entry);
            }
        } finally {
            decompiler.dispose();
        }
    }
}
