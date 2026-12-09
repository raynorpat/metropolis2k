// Decompile every function to <outDir>/<program>/<address>.c and write index.tsv.
// Failures are written to reports/decomp_failures.tsv (run from the repo root).
// Argument: output directory
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.List;

public class ExportDecomp extends GhidraScript {
    private static String clean(String text) {
        return text == null ? "" : text.replace('\t', ' ').replace('\r', ' ').replace('\n', ' ').trim();
    }

    @Override
    public void run() throws Exception {
        Path dir = Paths.get(getScriptArgs()[0], currentProgram.getName());
        Files.createDirectories(dir);
        DecompInterface decompiler = new DecompInterface();
        decompiler.openProgram(currentProgram);
        int exported = 0;
        int failed = 0;
        List<String[]> failureRows = new ArrayList<>();
        try (PrintWriter index = new PrintWriter(Files.newBufferedWriter(dir.resolve("index.tsv")))) {
            index.println("address\tname\tfile");
            for (Function function : currentProgram.getFunctionManager().getFunctions(true)) {
                if (function.isExternal()) {
                    continue;
                }
                DecompileResults result = decompiler.decompileFunction(function, 60, monitor);
                if (!result.decompileCompleted()) {
                    failed++;
                    String reason = clean(result.getErrorMessage());
                    failureRows.add(new String[] {
                        function.getEntryPoint().toString(),
                        function.getName(),
                        Long.toString(function.getBody().getNumAddresses()),
                        reason.isEmpty() ? "decompile did not complete" : reason
                    });
                    continue;
                }
                String file = function.getEntryPoint() + ".c";
                Files.writeString(dir.resolve(file), result.getDecompiledFunction().getC());
                index.println(function.getEntryPoint() + "\t" + function.getName() + "\t" + file);
                exported++;
            }
        }
        Path failures = Paths.get("reports", "decomp_failures.tsv");
        Files.createDirectories(failures.getParent());
        try (PrintWriter out = new PrintWriter(Files.newBufferedWriter(failures))) {
            out.print("address\tname\tsize\treason\n");
            for (String[] row : failureRows) {
                out.print(String.join("\t", row) + "\n");
            }
        }
        println("ExportDecomp: " + exported + " functions exported, " + failed + " failed");
    }
}
