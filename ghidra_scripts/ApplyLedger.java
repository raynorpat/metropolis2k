// Apply reports/functions.tsv to the program: rename each confirmed/hypothesis
// function, set a plate comment from its purpose and evidence, and report rows
// that could not be applied.  Argument: path to reports/functions.tsv
//
// Header (tab-separated, exact):
//   address  segment  name  purpose  evidence  status
// Rows are applied only for status confirmed or hypothesis.  A missing function
// is created only when the address starts with a known 68k code prologue.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.List;

public class ApplyLedger extends GhidraScript {
    private static final String HEADER =
            "address\tsegment\tname\tpurpose\tevidence\tstatus";

    private static boolean isKnownCodeEntry(byte[] bytes) {
        if (bytes == null || bytes.length < 2) {
            return false;
        }
        int word = ((bytes[0] & 0xFF) << 8) | (bytes[1] & 0xFF);
        return word == 0x4E56   // LINK A6
                || word == 0x48E7 // MOVEM.L ...,-(SP)
                || word == 0x2F0E // MOVE.L A6,-(SP)
                || word == 0x2F0F // MOVE.L A7,-(SP)
                || word == 0x4E71 // NOP
                || word == 0x4E75; // RTS
    }

    private static String identifier(String name) {
        String cleaned = name.replaceAll("[^A-Za-z0-9_]", "_");
        if (cleaned.isEmpty()) {
            cleaned = "unnamed";
        }
        if (Character.isDigit(cleaned.charAt(0))) {
            cleaned = "_" + cleaned;
        }
        return cleaned;
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 1) {
            println("ApplyLedger: usage: ApplyLedger.java <functions.tsv>");
            return;
        }
        List<String> lines = Files.readAllLines(Paths.get(args[0]));
        if (lines.isEmpty() || !lines.get(0).equals(HEADER)) {
            println("ApplyLedger: unexpected header in " + args[0]);
            return;
        }

        int applied = 0;
        int missing = 0;
        for (int i = 1; i < lines.size(); i++) {
            String line = lines.get(i);
            if (line.isBlank()) {
                continue;
            }
            String[] field = line.split("\t", -1);
            if (field.length != 6) {
                println("ApplyLedger: row " + (i + 1) + " has " + field.length
                        + " columns, expected 6; skipped");
                missing++;
                continue;
            }
            String status = field[5].trim();
            if (!status.equals("confirmed") && !status.equals("hypothesis")) {
                continue;
            }
            String addressText = field[0].trim();
            String name = identifier(field[2].trim());
            String purpose = field[3].trim();
            String evidence = field[4].trim();

            Address address;
            try {
                address = toAddr(Long.parseLong(addressText, 16));
            } catch (NumberFormatException e) {
                println("ApplyLedger: bad address '" + addressText + "'; skipped");
                missing++;
                continue;
            }

            Function function = getFunctionAt(address);
            boolean created = false;
            if (function == null) {
                byte[] bytes = getBytes(address, 2);
                if (!isKnownCodeEntry(bytes)) {
                    println("ApplyLedger: skipped " + addressText + " " + name
                            + " (not a function and no known code prologue)");
                    missing++;
                    continue;
                }
                if (getInstructionAt(address) == null) {
                    disassemble(address);
                }
                function = createFunction(address, null);
                created = function != null;
            }
            if (function == null) {
                println("ApplyLedger: missing " + addressText + " " + name
                        + " (could not create a function)");
                missing++;
                continue;
            }

            function.setName(name, SourceType.USER_DEFINED);
            setPlateComment(address, purpose + "\n\nEvidence: " + evidence);
            println("ApplyLedger: " + addressText + " " + name
                    + (created ? " (created)" : "") + " [" + status + "]");
            applied++;
        }
        println("ApplyLedger: applied=" + applied + " missing=" + missing);
    }
}
