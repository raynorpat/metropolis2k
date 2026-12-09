// Name every Toolbox/OS trap instruction from a trap-word table and write a census.
// Arguments: <traps.json> <census.tsv>
// traps.json comes from https://github.com/sp00nznet/macrecomp (MIT):
// {"traps": {"0xA86E": "InitGraf", ...}}
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.HashMap;
import java.util.Map;
import java.util.TreeMap;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

public class LabelTraps extends GhidraScript {
    // Bits 8 and 9 of a trap word are flags, not part of the routine number.
    private static long canonical(long word) {
        return (word & 0x0800) != 0 ? (0xA800 | (word & 0x03FF)) : (0xA000 | (word & 0x00FF));
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        Map<String, String> traps = new HashMap<>();
        Pattern entry = Pattern.compile("\"(0x[0-9A-Fa-f]{4})\"\\s*:\\s*\"([^\"]*)\"");
        Matcher table = entry.matcher(Files.readString(Paths.get(args[0])));
        while (table.find()) {
            traps.put(table.group(1).toUpperCase().replace("0X", "0x"), table.group(2));
        }

        Map<Long, Integer> census = new TreeMap<>();
        Map<Long, String> names = new HashMap<>();
        Pattern number = Pattern.compile("(0x)?([0-9a-fA-F]+)\\s*$");
        InstructionIterator it = currentProgram.getListing().getInstructions(true);
        while (it.hasNext()) {
            Instruction insn = it.next();
            if (!insn.getMnemonicString().equals("atrapm")) {
                continue;
            }
            Matcher digits = number.matcher(insn.toString());
            if (!digits.find()) {
                continue;
            }
            long value = digits.group(1) != null ? Long.parseLong(digits.group(2), 16) : Long.parseLong(digits.group(2));
            long word = 0xA000 | value;
            // Try the raw word first: the table keys OS traps by their flagged word
            // (0xA11E NewPtr), so the canonical form can miss. Fall back to canonical,
            // then to the flagged variant.
            String name = traps.get(String.format("0x%04X", word));
            if (name == null) {
                name = traps.get(String.format("0x%04X", canonical(word)));
            }
            if (name == null) {
                name = traps.get(String.format("0x%04X", word | 0x0800));
            }
            if (name == null) {
                name = String.format("trap_%04X", word);
            }
            names.put(word, name);
            setEOLComment(insn.getAddress(), name);
            // The decompiler emits pre-comments into the exported C, but not end-of-line comments.
            setPreComment(insn.getAddress(), name);
            census.merge(word, 1, Integer::sum);
        }

        StringBuilder out = new StringBuilder("word\tname\tsites\n");
        int sites = 0;
        for (Map.Entry<Long, Integer> e : census.entrySet()) {
            out.append(String.format("0x%04X", e.getKey())).append('\t')
               .append(names.getOrDefault(e.getKey(), "?")).append('\t')
               .append(e.getValue()).append('\n');
            sites += e.getValue();
        }
        Files.writeString(Paths.get(args[1]), out.toString());
        println("LabelTraps: " + census.size() + " distinct traps, " + sites + " call sites");
    }
}
