// Decompile every function to <outDir>/<program>/<address>.c and write index.tsv.
// Argument: output directory
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

public class ExportDecomp extends GhidraScript {
    @Override
    public void run() throws Exception {
        Path dir = Paths.get(getScriptArgs()[0], currentProgram.getName());
        Files.createDirectories(dir);
        DecompInterface decompiler = new DecompInterface();
        decompiler.openProgram(currentProgram);
        int exported = 0;
        int failed = 0;
        try (PrintWriter index = new PrintWriter(Files.newBufferedWriter(dir.resolve("index.tsv")))) {
            index.println("address\tname\tfile");
            for (Function function : currentProgram.getFunctionManager().getFunctions(true)) {
                if (function.isExternal()) {
                    continue;
                }
                DecompileResults result = decompiler.decompileFunction(function, 60, monitor);
                if (!result.decompileCompleted()) {
                    failed++;
                    continue;
                }
                String file = function.getEntryPoint() + ".c";
                Files.writeString(dir.resolve(file), result.getDecompiledFunction().getC());
                index.println(function.getEntryPoint() + "\t" + function.getName() + "\t" + file);
                exported++;
            }
        }
        println("ExportDecomp: " + exported + " functions exported, " + failed + " failed");
    }
}
