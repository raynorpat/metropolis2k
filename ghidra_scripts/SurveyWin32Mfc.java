// SurveyWin32Mfc.java - MFC 3.x class and message-map survey for simdemo.exe.
//
// Run headless after importing the PE at its preferred base (0x400000):
//
//   analyzeHeadless work/ghidra/win32 SimcityWin32 \
//       -process simdemo.exe -noanalysis \
//       -scriptPath ghidra_scripts \
//       -postScript SurveyWin32Mfc.java reports/win32_functions.tsv
//
// The script scans .rdata/.data for 24-byte CRuntimeClass records and
// AFX_MSGMAP/AFX_MSGMAP_ENTRY tables, correlates a class to its message map
// through the adjacent GetRuntimeClass / GetMessageMap `mov eax, imm32; ret`
// stubs, and writes the report rows named in the Win32 M0 plan.
//
// Every landmark function row is re-validated at run time against at least two
// independent signals (a string reference, an import IAT reference, a data
// reference, a vtable slot, or a direct call).  A landmark whose checks no
// longer hold is downgraded to `hypothesis` rather than silently retained.
//
// The script is deterministic: no hashing of unordered collections, final rows
// are sorted by address, and line endings are LF.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;

public class SurveyWin32Mfc extends GhidraScript {

    private static final String HEADER =
            "address\tname\tclass\tstatus\tevidence\tcpp_symbol\tname_source";

    private static final long CLASS_SIZE = 24;
    private static final long ENTRY_SIZE = 24;
    private static final int MAX_ENTRIES = 256;

    private static final class ClassInfo {
        long address;
        String name;
        int objectSize;
        int schema;
        long createObject;
        long baseAddress;
        long nextAddress;
        String baseName;
        long messageMap;
        long getMessageMap;
        long runtimeStub;
    }

    private static final class MapInfo {
        long address;
        long baseMap;
        long entries;
        int count;
    }

    private static final class Check {
        boolean ok;
        String evidence;
        Check(boolean ok, String evidence) {
            this.ok = ok;
            this.evidence = evidence;
        }
    }

    private final Map<Long, ClassInfo> classes = new TreeMap<>();
    private final Map<Long, MapInfo> maps = new TreeMap<>();
    private final List<long[]> codeStubs = new ArrayList<>(); // {stub, immediate}
    private MemoryBlock textBlock;
    private MemoryBlock rdataBlock;
    private MemoryBlock dataBlock;

    // ------------------------------------------------------------------
    // memory helpers

    private long u32(long va) {
        try {
            return getInt(toAddr(va)) & 0xffffffffL;
        } catch (Exception e) {
            return -1;
        }
    }

    private int s32(long va) {
        return (int) u32(va);
    }

    private boolean readable(long va, long n) {
        try {
            toAddr(va);
            byte[] b = getBytes(toAddr(va), (int) n);
            return b != null && b.length == n;
        } catch (Exception e) {
            return false;
        }
    }

    private String cstring(long va) {
        if (va <= 0 || va > 0xffffffffL) {
            return null;
        }
        StringBuilder sb = new StringBuilder();
        try {
            for (int i = 0; i < 80; i++) {
                byte b = getByte(toAddr(va + i));
                if (b == 0) {
                    return sb.toString();
                }
                if (b < 0x20 || b > 0x7e) {
                    return null;
                }
                sb.append((char) (b & 0xff));
            }
        } catch (Exception e) {
            return null;
        }
        return null;
    }

    private boolean isExecutable(long va) {
        if (va <= 0) {
            return false;
        }
        MemoryBlock b = currentProgram.getMemory().getBlock(toAddr(va));
        return b != null && b.isExecute();
    }

    private boolean isData(long va) {
        if (va <= 0) {
            return false;
        }
        MemoryBlock b = currentProgram.getMemory().getBlock(toAddr(va));
        return b != null && (b.getName().equals(rdataBlock.getName())
                || b.getName().equals(dataBlock.getName()));
    }

    private byte[] blockBytes(MemoryBlock b) {
        try {
            long size = b.getSize();
            if (size <= 0 || size > 0x400000) {
                return null;
            }
            return getBytes(b.getStart(), (int) size);
        } catch (Exception e) {
            return null;
        }
    }

    private long blockVa(MemoryBlock b, int offset) {
        return b.getStart().getOffset() + offset;
    }

    // ------------------------------------------------------------------
    // CRuntimeClass scan

    private boolean plausibleClassName(long namePtr) {
        if (!isData(namePtr)) {
            return false;
        }
        String s = cstring(namePtr);
        if (s == null || s.length() < 3 || s.length() > 40 || s.charAt(0) != 'C') {
            return false;
        }
        for (int i = 1; i < s.length(); i++) {
            char c = s.charAt(i);
            if (!(Character.isLetterOrDigit(c) || c == '_')) {
                return false;
            }
        }
        // MFC class names are CamelCase (CDC is a short all-caps exception).
        // This rejects data strings such as CITIES that happen to start with C.
        boolean hasLower = false;
        for (int i = 1; i < s.length(); i++) {
            if (Character.isLowerCase(s.charAt(i))) {
                hasLower = true;
                break;
            }
        }
        if (s.length() > 4 && !hasLower) {
            return false;
        }
        return true;
    }

    private boolean isFunctionEntry(long va) {
        if (!isExecutable(va)) {
            return false;
        }
        if (getFunctionAt(toAddr(va)) != null) {
            return true;
        }
        Instruction ins = getInstructionAt(toAddr(va));
        if (ins == null && readable(va, 1)) {
            disassemble(toAddr(va));
            ins = getInstructionAt(toAddr(va));
        }
        if (ins == null) {
            return false;
        }
        long target = resolveThunk(va);
        if (target != va) {
            return getFunctionAt(toAddr(target)) != null
                    || getInstructionAt(toAddr(target)) != null;
        }
        // A few MFC CreateObject bodies were not split into functions by
        // analysis; accept only a decodable code opening at the pointer.
        String m = ins.getMnemonicString();
        return m.equalsIgnoreCase("PUSH") || m.equalsIgnoreCase("MOV")
                || m.equalsIgnoreCase("SUB") || m.equalsIgnoreCase("TEST")
                || m.equalsIgnoreCase("CMP") || m.equalsIgnoreCase("XOR")
                || m.equalsIgnoreCase("LEA");
    }

    private void scanClasses() {
        Map<Long, ClassInfo> preliminary = new TreeMap<>();
        for (MemoryBlock b : new MemoryBlock[] {rdataBlock, dataBlock}) {
            byte[] buf = blockBytes(b);
            if (buf == null) {
                continue;
            }
            for (int off = 0; off + CLASS_SIZE <= buf.length; off += 4) {
                long va = blockVa(b, off);
                long namePtr = u32(buf, off);
                if (namePtr < 0 || !plausibleClassName(namePtr)) {
                    continue;
                }
                int size = (int) u32(buf, off + 4);
                int schema = (int) u32(buf, off + 8);
                long create = u32(buf, off + 12);
                if (size < 4 || size > 0x10000) {
                    continue;
                }
                if (schema != 0 && schema != 0xffff) {
                    continue;
                }
                if (create != 0 && !isFunctionEntry(create)) {
                    continue;
                }
                ClassInfo ci = new ClassInfo();
                ci.address = va;
                ci.name = cstring(namePtr);
                ci.objectSize = size;
                ci.schema = schema;
                ci.createObject = create;
                ci.baseAddress = u32(buf, off + 16);
                ci.nextAddress = u32(buf, off + 20);
                preliminary.put(va, ci);
            }
        }
        for (ClassInfo ci : preliminary.values()) {
            if (ci.baseAddress == ci.address) {
                continue;
            }
            // An unresolved base is kept and emitted as a hypothesis; only the
            // GetRuntimeClass-stub requirement decides whether a row is real.
            classes.put(ci.address, ci);
        }
        for (ClassInfo ci : classes.values()) {
            ClassInfo base = classes.get(ci.baseAddress);
            ci.baseName = base == null ? null : base.name;
        }
    }

    private static long u32(byte[] buf, int off) {
        return (buf[off] & 0xffL)
                | ((buf[off + 1] & 0xffL) << 8)
                | ((buf[off + 2] & 0xffL) << 16)
                | ((buf[off + 3] & 0xffL) << 24);
    }

    // ------------------------------------------------------------------
    // `mov eax, imm32; ret` stubs

    private void scanStubs() {
        byte[] buf = blockBytes(textBlock);
        if (buf == null) {
            return;
        }
        for (int off = 0; off + 6 <= buf.length; off++) {
            if ((buf[off] & 0xff) != 0xb8) {
                continue;
            }
            if ((buf[off + 5] & 0xff) != 0xc3) {
                continue;
            }
            long imm = u32(buf, off + 1);
            codeStubs.add(new long[] {blockVa(textBlock, off), imm});
        }
    }

    // ------------------------------------------------------------------
    // AFX_MSGMAP / AFX_MSGMAP_ENTRY scan

    private int walkEntries(long entries) {
        if (!isData(entries)) {
            return -1;
        }
        int count = 0;
        for (int i = 0; i < MAX_ENTRIES; i++) {
            long e = entries + i * ENTRY_SIZE;
            if (!readable(e, ENTRY_SIZE)) {
                return -1;
            }
            long msg = u32(e);
            long code = u32(e + 4);
            long id = u32(e + 8);
            long last = u32(e + 12);
            long sig = u32(e + 16);
            long pfn = u32(e + 20);
            if (sig == 0) {
                return count == 0 ? -1 : count;
            }
            if (msg < 0 || code < 0 || id < 0 || last < 0 || sig < 0) {
                return -1;
            }
            if (msg > 0x10000 || (code > 0x10000 && code != 0xffffffffL)
                    || id > 0x10000 || last > 0x10000 || sig > 0x10000) {
                return -1;
            }
            if (!isExecutable(pfn)) {
                return -1;
            }
            count++;
        }
        return -1;
    }

    private void scanMaps() {
        Map<Long, MapInfo> preliminary = new TreeMap<>();
        for (MemoryBlock b : new MemoryBlock[] {rdataBlock, dataBlock}) {
            byte[] buf = blockBytes(b);
            if (buf == null) {
                continue;
            }
            for (int off = 0; off + 8 <= buf.length; off += 4) {
                long entries = u32(buf, off + 4);
                if (entries < 0) {
                    continue;
                }
                int count = walkEntries(entries);
                if (count < 0) {
                    continue;
                }
                MapInfo mi = new MapInfo();
                mi.address = blockVa(b, off);
                mi.baseMap = u32(buf, off);
                mi.entries = entries;
                mi.count = count;
                preliminary.put(mi.address, mi);
            }
        }
        for (MapInfo mi : preliminary.values()) {
            maps.put(mi.address, mi);
        }
    }

    private long mapStubFor(long mapAddress) {
        long best = -1;
        for (long[] s : codeStubs) {
            if (s[1] == mapAddress) {
                if (best < 0 || s[0] < best) {
                    best = s[0];
                }
            }
        }
        return best;
    }

    private void correlateClassesAndMaps() {
        for (ClassInfo ci : classes.values()) {
            long runtimeStub = -1;
            for (long[] s : codeStubs) {
                if (s[1] == ci.address && (runtimeStub < 0 || s[0] < runtimeStub)) {
                    runtimeStub = s[0];
                }
            }
            if (runtimeStub < 0) {
                continue;
            }
            ci.runtimeStub = runtimeStub;
            long bestStub = -1;
            long bestDistance = Long.MAX_VALUE;
            for (Map.Entry<Long, MapInfo> me : maps.entrySet()) {
                long stub = mapStubFor(me.getKey());
                if (stub < 0) {
                    continue;
                }
                long d = Math.abs(stub - runtimeStub);
                if (d <= 0x40 && d < bestDistance) {
                    bestDistance = d;
                    bestStub = me.getKey();
                    ci.getMessageMap = stub;
                }
            }
            if (bestStub >= 0) {
                ci.messageMap = bestStub;
            }
        }
    }

    // ------------------------------------------------------------------
    // validation helpers for landmark rows

    private Check checkStringRef(long func, long stringVa, String expected) {
        String actual = cstring(stringVa);
        if (actual == null || !actual.equals(expected)) {
            return new Check(false, "string at " + hex(stringVa) + " is not \"" + expected + "\"");
        }
        for (Reference r : getReferencesTo(toAddr(stringVa))) {
            Function f = getFunctionContaining(r.getFromAddress());
            if (f != null && f.getEntryPoint().getOffset() == func) {
                return new Check(true, "references \"" + expected + "\" @" + hex(stringVa));
            }
        }
        return new Check(false, "no reference to \"" + expected + "\" from " + hex(func));
    }

    private Check checkDataRef(long func, long dataVa, String label) {
        for (Reference r : getReferencesTo(toAddr(dataVa))) {
            Function f = getFunctionContaining(r.getFromAddress());
            if (f != null && f.getEntryPoint().getOffset() == func) {
                return new Check(true, "references " + label + " @" + hex(dataVa));
            }
        }
        return new Check(false, "no reference to " + label + " @" + hex(dataVa));
    }

    private Check checkStringExists(long stringVa, String expected) {
        String actual = cstring(stringVa);
        if (actual != null && actual.equals(expected)) {
            return new Check(true, "literal \"" + expected + "\" @" + hex(stringVa));
        }
        return new Check(false, "literal at " + hex(stringVa) + " is not \"" + expected + "\"");
    }

    private Check checkMessageMapEntry(long mapAddress, long commandId, long handler) {
        MapInfo mi = maps.get(mapAddress);
        if (mi == null) {
            return new Check(false, "AFX_MSGMAP " + hex(mapAddress) + " not found");
        }
        long want = resolveThunk(handler);
        for (int i = 0; i < mi.count; i++) {
            long e = mi.entries + i * ENTRY_SIZE;
            long msg = u32(e);
            long id = u32(e + 8);
            long last = u32(e + 12);
            long pfn = u32(e + 20);
            if (msg == 0x111 && id <= commandId && commandId <= last
                    && resolveThunk(pfn) == want) {
                return new Check(true, "AFX_MSGMAP " + hex(mapAddress) + " entry " + i
                        + " maps WM_COMMAND id " + hex(commandId) + " to " + hex(handler)
                        + (pfn == handler ? "" : " via thunk " + hex(pfn)));
            }
        }
        return new Check(false, "AFX_MSGMAP " + hex(mapAddress)
                + " has no WM_COMMAND " + hex(commandId) + " -> " + hex(handler));
    }

    // References to an import are recorded against the IAT slot, not the
    // EXTERNAL symbol, so callers pass the slot address from the PE import table.
    private Check checkIatRef(long func, long iatVa, String label) {
        for (Reference r : getReferencesTo(toAddr(iatVa))) {
            Function f = getFunctionContaining(r.getFromAddress());
            if (f != null && f.getEntryPoint().getOffset() == func) {
                return new Check(true, "calls " + label + " via IAT " + hex(iatVa));
            }
        }
        return new Check(false, "no " + label + " IAT reference from " + hex(func));
    }

    private Check checkCall(long func, long callee, String label) {
        Function f = getFunctionAt(toAddr(func));
        if (f == null) {
            f = getFunctionContaining(toAddr(func));
        }
        long want = resolveThunk(callee);
        if (f != null) {
            for (Address a : f.getBody().getAddresses(true)) {
                Instruction ins = getInstructionAt(a);
                if (ins == null || !ins.getMnemonicString().equalsIgnoreCase("CALL")) {
                    continue;
                }
                Address[] flows = ins.getFlows();
                if (flows == null) {
                    continue;
                }
                for (Address target : flows) {
                    if (resolveThunk(target.getOffset()) == want) {
                        return new Check(true, "calls " + label + " @" + hex(callee)
                                + (target.getOffset() == callee ? ""
                                        : " via thunk " + hex(target.getOffset())));
                    }
                }
            }
        }
        return new Check(false, "no call to " + label + " @" + hex(callee));
    }

    private long resolveThunk(long va) {
        long cur = va;
        for (int depth = 0; depth < 4; depth++) {
            Instruction ins = getInstructionAt(toAddr(cur));
            if (ins == null) {
                return cur;
            }
            if (!ins.getMnemonicString().equalsIgnoreCase("JMP")) {
                return cur;
            }
            Address[] flows = ins.getFlows();
            if (flows == null || flows.length == 0) {
                return cur;
            }
            cur = flows[0].getOffset();
        }
        return cur;
    }

    private long vtableSlot(long vtable, long offset) {
        long v = u32(vtable + offset);
        return v < 0 ? -1 : resolveThunk(v);
    }

    // ------------------------------------------------------------------
    // report assembly

    private static String hex(long value) {
        return String.format("%08X", value & 0xffffffffL);
    }

    private static String clean(String s) {
        return s.replace('\t', ' ').replace('\r', ' ').replace('\n', ' ');
    }

    private void addRow(List<String> rows, long address, String name, String cls,
            String status, String evidence, String cppSymbol, String nameSource) {
        rows.add(hex(address) + "\t" + clean(name) + "\t" + clean(cls) + "\t"
                + status + "\t" + clean(evidence) + "\t" + clean(cppSymbol) + "\t"
                + nameSource);
    }

    private String classEvidence(ClassInfo ci) {
        String base = ci.baseAddress == 0
                ? "m_pBaseClass=0"
                : "m_pBaseClass=" + hex(ci.baseAddress)
                        + (ci.baseName == null ? "" : " \"" + ci.baseName + "\"");
        String next = ci.nextAddress == 0 ? "m_pNextClass=0"
                : "m_pNextClass=" + hex(ci.nextAddress);
        String map = ci.messageMap == 0 ? "message map not correlated"
                : "AFX_MSGMAP @" + hex(ci.messageMap) + " ("
                        + maps.get(ci.messageMap).count + " entries)";
        return "CRuntimeClass 24-byte layout: m_lpszClassName=\"" + ci.name + "\" (@"
                + hex(namePointerOf(ci)) + "), m_nObjectSize=" + ci.objectSize
                + ", m_wSchema=0x" + Integer.toHexString(ci.schema).toUpperCase()
                + ", m_pfnCreateObject=" + (ci.createObject == 0 ? "0" : hex(ci.createObject))
                + "; " + base + "; " + next + "; " + map;
    }

    private long namePointerOf(ClassInfo ci) {
        return u32(ci.address);
    }

    private String classCpp(ClassInfo ci) {
        if (ci.baseName == null) {
            return "class " + ci.name;
        }
        return "class " + ci.name + " : public " + ci.baseName;
    }

    private void emitClassRows(List<String> rows) {
        for (ClassInfo ci : classes.values()) {
            if (ci.runtimeStub <= 0) {
                continue;
            }
            String status = "confirmed";
            if (ci.baseAddress != 0 && ci.baseName == null) {
                status = "hypothesis";
            }
            addRow(rows, ci.address, ci.name, ci.name, status,
                    classEvidence(ci), classCpp(ci), "binary");
        }
        // CSimcityApp has no CRuntimeClass (it is declared without
        // DECLARE_DYNAMIC in this build); record the object and its vtable instead.
        addRow(rows, 0x4b6a70L, "CSimcityApp", "CSimcityApp", "hypothesis",
                "global CWinApp-derived object at 0x4B6A70; vtable 0x4C68F8 is set by "
                        + "CSimcityApp::CSimcityApp @00475B4C; no CRuntimeClass record/name "
                        + "string exists, so the class name is inferred from CSimcityDoc/CSimcityView",
                "class CSimcityApp : public CWinApp", "reconstructed");
    }

    private void emitMapRows(List<String> rows) {
        java.util.Set<Long> emitted = new java.util.HashSet<>();
        for (ClassInfo ci : classes.values()) {
            if (ci.runtimeStub <= 0 || ci.messageMap == 0 || ci.getMessageMap == 0) {
                continue;
            }
            emitMapRow(rows, ci.getMessageMap, ci.messageMap, ci.name, emitted);
        }
        emitMapRow(rows, 0x475b46L, 0x4c6590L, "CSimcityApp", emitted);
    }

    private void emitMapRow(List<String> rows, long stub, long mapAddress,
            String className, java.util.Set<Long> emitted) {
        if (!emitted.add(stub)) {
            return;
        }
        MapInfo mi = maps.get(mapAddress);
        if (mi == null) {
            return;
        }
        String extra = mapAddress == 0x4c6590L
                ? "; app command IDs 0xE100/0xE101/0xE140/0xE141/0x8021-0x8026"
                : "";
        addRow(rows, stub, className + "::GetMessageMap", className,
                "confirmed",
                "stub " + hex(stub)
                        + " returns AFX_MSGMAP @" + hex(mi.address)
                        + "; pBaseMessageMap=" + hex(mi.baseMap)
                        + ", lpEntries=" + hex(mi.entries)
                        + "; " + mi.count + " AFX_MSGMAP_ENTRY records, terminator nSig=0"
                        + extra,
                "const AFX_MSGMAP* " + className + "::GetMessageMap() const",
                "binary");
    }

    // A landmark function row: the status is confirmed only when every check
    // passes; otherwise it is emitted as a hypothesis with the missing checks.
    private static final class Landmark {
        long address;
        String name;
        String cls;
        String cpp;
        String initialStatus;
        String nameSource;
        List<Check> checks = new ArrayList<>();
        String manual;
        void add(Check c) {
            checks.add(c);
        }
    }

    private void emitLandmarks(List<String> rows) {
        List<Landmark> landmarks = new ArrayList<>();

        Landmark appCtor = landmark(0x475b4cL, "CSimcityApp::CSimcityApp",
                "CSimcityApp", "CSimcityApp::CSimcityApp()", "confirmed",
                "constructor called by static init @0047606B with this=0x4B6A70");
        appCtor.add(checkDataRef(0x47606bL, 0x4b6a70L, "theApp object"));
        appCtor.add(checkDataRef(0x475b4cL, 0x4c68f8L, "CSimcityApp vtable"));
        landmarks.add(appCtor);

        Landmark init = landmark(0x476077L, "CSimcityApp::InitInstance",
                "CSimcityApp", "BOOL CSimcityApp::InitInstance()", "confirmed",
                "AfxWinMain calls app vtable 0x4C68F8 slot +0x30");
        long initSlot = vtableSlot(0x4c68f8L, 0x30);
        init.add(new Check(initSlot == 0x476077L,
                initSlot == 0x476077L
                        ? "vtable 0x4C68F8 +0x30 resolves to 00476077"
                        : "vtable slot +0x30 resolves to " + hex(initSlot)));
        init.add(checkDataRef(0x476077L, 0x4ce568L, "CSimcityDoc CRuntimeClass"));
        init.add(checkDataRef(0x476077L, 0x4ce6d8L, "CSimcityView CRuntimeClass"));
        init.add(checkDataRef(0x476077L, 0x4d2820L, "CMyMDIChildWnd CRuntimeClass"));
        landmarks.add(init);

        Landmark loadDemo = landmark(0x426a53L, "CSimcityApp::LoadDemoCity",
                "CSimcityApp", "void CSimcityApp::LoadDemoCity()", "hypothesis",
                "handler 0x8021 in app message map 0x4C6590 (stub 0x475B46); "
                        + "it writes this+0x320/this+0x32C/this+0x334, beyond the 100-byte "
                        + "CSimcityDoc object, so it is not a CSimcityDoc method; app command "
                        + "IDs 0xE100/0xE101/0xE140/0xE141/0x8021-0x8026");
        loadDemo.add(checkStringRef(0x426a53L, 0x4cf1e4L, "democity.sc2"));
        loadDemo.add(checkStringRef(0x426a53L, 0x4cf1dcL, "CITIES"));
        loadDemo.add(checkCall(0x426a53L, 0x427284L, "CityFile::Open"));
        loadDemo.add(checkMessageMapEntry(0x4c6590L, 0x8021L, 0x426a53L));
        landmarks.add(loadDemo);

        Landmark open = landmark(0x427284L, "CityFile::Open",
                "CityFile", "bool CityFile::Open(const char* path)", "confirmed",
                "opens the city file through the MFC CFile wrapper");
        open.add(checkCall(0x427284L, 0x4273d9L, "CityFile::Load"));
        open.add(checkDataRef(0x427284L, 0x4b3938L, "city path CString"));
        open.add(checkDataRef(0x427284L, 0x4b3700L, "CFile error object"));
        landmarks.add(open);

        Landmark cityLoad = landmark(0x4273d9L, "CityFile::Load",
                "CityFile", "bool CityFile::Load(CFile*, const char* path)", "confirmed",
                "big-endian FORM/SCDH chunk walker");
        cityLoad.add(checkStringRef(0x4273d9L, 0x4cf28cL, "ALTM"));
        cityLoad.add(checkStringRef(0x4273d9L, 0x4cf284L, "XTER"));
        cityLoad.add(checkStringRef(0x4273d9L, 0x4cf1f4L, "CNAM"));
        landmarks.add(cityLoad);

        Landmark header = landmark(0x427f9bL, "CityFile::ReadHeader",
                "CityFile", "bool CityFile::ReadHeader(CFile*, ...)", "confirmed",
                "reads and validates the FORM/SCDH container header");
        header.add(checkStringRef(0x427f9bL, 0x4cf10cL, "FORM"));
        header.add(checkStringRef(0x427f9bL, 0x4cf104L, "SCDH"));
        landmarks.add(header);

        Landmark sprite = landmark(0x4297eeL, "SpriteBank::Load",
                "SpriteBank", "bool SpriteBank::Load(int bank)", "confirmed",
                "loads the CString array at 0x4B2D60, whose literals are large.dat "
                        + "(0x4D1E9C), smallmed.dat (0x4D1E8C) and special.dat (0x4D1E7C)");
        sprite.add(checkDataRef(0x4297eeL, 0x4b2d60L, "large.dat CString array"));
        sprite.add(checkDataRef(0x4297eeL, 0x4cf2d0L, "sprite bank index array"));
        sprite.add(checkStringExists(0x4d1e9cL, "large.dat"));
        sprite.add(checkStringExists(0x4d1e8cL, "smallmed.dat"));
        sprite.add(checkStringExists(0x4d1e7cL, "special.dat"));
        landmarks.add(sprite);

        Landmark text = landmark(0x4248baL, "TextBank::GetText",
                "TextBank", "LPVOID TextBank::GetText(char* file, int id)", "confirmed",
                "reads the DATA_/TEXT_ pair and scans the IDX table for a text id");
        text.add(checkStringRef(0x4248baL, 0x4cf138L, "TEXT_"));
        text.add(checkStringRef(0x4248baL, 0x4cf148L, "DATA_"));
        text.add(checkStringRef(0x4248baL, 0x4ce3a8L, "PATHS"));
        landmarks.add(text);

        Landmark mapDraw = landmark(0x429d26L, "MapRenderer::DrawMap",
                "MapRenderer", "void MapRenderer::DrawMap(unsigned short x, unsigned short y)", "hypothesis",
                "renderer role is clear from the two 128x128 map planes and sprite record table; "
                        + "the C++ name is reconstructed, not a binary symbol");
        mapDraw.add(checkDataRef(0x429d26L, 0x4b2df0L, "XTER map plane"));
        mapDraw.add(checkDataRef(0x429d26L, 0x4b50f0L, "XBLD map plane"));
        landmarks.add(mapDraw);

        Landmark onDraw = landmark(0x40adb6L, "CSimcityView::OnDraw",
                "CSimcityView", "void CSimcityView::OnDraw(CDC* pDC)", "confirmed",
                "CSimcityView vtable slot +0x9C; blits the map CDib into the view DC");
        long onDrawSlot = vtableSlot(0x4bcd18L, 0x9c);
        onDraw.add(new Check(onDrawSlot == 0x40adb6L,
                onDrawSlot == 0x40adb6L
                        ? "CSimcityView vtable 0x4BCD18 +0x9C resolves to 0040ADB6"
                        : "view vtable slot +0x9C resolves to " + hex(onDrawSlot)));
        onDraw.add(checkIatRef(0x40adb6L, 0x4d77bcL, "PatBlt"));
        landmarks.add(onDraw);

        Landmark dibCreate = landmark(0x46545bL, "CDib::Create",
                "CDib", "bool CDib::Create(int width, int heightScale)", "confirmed",
                "8-bpp BITMAPINFO with biHeight = this+0x18 * heightScale; the DIB is "
                        + "top-down only when this+0x18 == -1");
        dibCreate.add(checkIatRef(0x46545bL, 0x4d781cL, "CreateDIBSection"));
        dibCreate.add(checkIatRef(0x46545bL, 0x4d77f4L, "GetPaletteEntries"));
        landmarks.add(dibCreate);

        Landmark dibCreate2 = landmark(0x465302L, "CDib::CreateFromBitmapInfo",
                "CDib", "bool CDib::Create(BITMAPINFO*)", "confirmed",
                "creates the DIB section from a caller-supplied BITMAPINFO");
        dibCreate2.add(checkIatRef(0x465302L, 0x4d781cL, "CreateDIBSection"));
        dibCreate2.add(checkDataRef(0x465302L, 0x4d1eccL, "global memory DC"));
        landmarks.add(dibCreate2);

        Landmark blit = landmark(0x466caeL, "CDib::Blit",
                "CDib", "BOOL CDib::Blit(HDC, int, int, int, int, int, int)", "confirmed",
                "selects the DIB and palette, then BitBlt SRCCOPY");
        blit.add(checkIatRef(0x466caeL, 0x4d7804L, "BitBlt"));
        blit.add(checkIatRef(0x466caeL, 0x4d7830L, "SelectPalette"));
        landmarks.add(blit);

        Landmark blitFull = landmark(0x466e06L, "CDib::BlitFull",
                "CDib", "BOOL CDib::BlitFull(HDC, int, int)", "confirmed",
                "blits the whole DIB at the given origin");
        blitFull.add(checkIatRef(0x466e06L, 0x4d7804L, "BitBlt"));
        blitFull.add(checkIatRef(0x466e06L, 0x4d77b8L, "RealizePalette"));
        landmarks.add(blitFull);

        Landmark palette = landmark(0x464c83L, "CDib::InitPalette",
                "CDib", "void CDib::InitPalette()", "confirmed",
                "creates the compatible DC and 256-colour palette");
        palette.add(checkIatRef(0x464c83L, 0x4d780cL, "CreatePalette"));
        palette.add(checkIatRef(0x464c83L, 0x4d77e4L, "GetDeviceCaps"));
        landmarks.add(palette);

        Landmark bmp = landmark(0x465921L, "CDib::LoadBMP",
                "CDib", "void CDib::LoadBMP(const char* path)", "confirmed",
                "BMP file reader used for the palette/bitmap assets");
        bmp.add(checkIatRef(0x465921L, 0x4d7ac0L, " _lopen"));
        bmp.add(checkIatRef(0x465921L, 0x4d7ad4L, " _lread"));
        bmp.add(checkIatRef(0x465921L, 0x4d7ad0L, " _llseek"));
        landmarks.add(bmp);

        for (Landmark lm : landmarks) {
            List<String> failed = new ArrayList<>();
            List<String> passed = new ArrayList<>();
            for (Check c : lm.checks) {
                if (c.ok) {
                    passed.add(c.evidence);
                } else {
                    failed.add(c.evidence);
                }
            }
            boolean ok = failed.isEmpty() && lm.checks.size() >= 2;
            String status = ok ? lm.initialStatus : "hypothesis";
            StringBuilder ev = new StringBuilder();
            if (lm.manual != null) {
                ev.append(lm.manual);
            }
            if (!passed.isEmpty()) {
                if (ev.length() > 0) {
                    ev.append("; ");
                }
                ev.append(String.join("; ", passed));
            }
            if (!failed.isEmpty()) {
                if (ev.length() > 0) {
                    ev.append("; ");
                }
                ev.append("unverified: ").append(String.join("; ", failed));
            }
            addRow(rows, lm.address, lm.name, lm.cls, status, ev.toString(), lm.cpp,
                    lm.nameSource);
        }
    }

    private Landmark landmark(long address, String name, String cls, String cpp,
            String initialStatus, String manual) {
        Landmark lm = new Landmark();
        lm.address = address;
        lm.name = name;
        lm.cls = cls;
        lm.cpp = cpp;
        lm.initialStatus = initialStatus;
        lm.manual = manual;
        lm.nameSource = "reconstructed";
        return lm;
    }

    // ------------------------------------------------------------------
    // entry point

    @Override
    public void run() throws Exception {
        for (MemoryBlock b : currentProgram.getMemory().getBlocks()) {
            String n = b.getName();
            if (n.equals(".text")) {
                textBlock = b;
            } else if (n.equals(".rdata")) {
                rdataBlock = b;
            } else if (n.equals(".data")) {
                dataBlock = b;
            }
        }
        if (textBlock == null || rdataBlock == null || dataBlock == null) {
            println("SurveyWin32Mfc: expected .text/.rdata/.data blocks; found "
                    + (textBlock != null) + "/" + (rdataBlock != null) + "/"
                    + (dataBlock != null));
            return;
        }

        scanClasses();
        scanStubs();
        scanMaps();
        correlateClassesAndMaps();

        println("SurveyWin32Mfc: " + classes.size() + " CRuntimeClass records, "
                + maps.size() + " AFX_MSGMAP records, " + codeStubs.size()
                + " `mov eax,imm32;ret` stubs");
        for (ClassInfo ci : classes.values()) {
            println("  " + hex(ci.address) + " " + ci.name + " size=" + ci.objectSize
                    + " base=" + (ci.baseName == null ? (ci.baseAddress == 0 ? "-" : hex(ci.baseAddress)) : ci.baseName)
                    + (ci.messageMap == 0 ? "" : " msgmap=" + hex(ci.messageMap)));
        }

        List<String> rows = new ArrayList<>();
        rows.add(HEADER);
        emitClassRows(rows);
        emitMapRows(rows);
        emitLandmarks(rows);

        List<String> body = new ArrayList<>(rows.subList(1, rows.size()));
        body.sort(Comparator.comparingLong(r -> Long.parseLong(r.substring(0, 8), 16)));
        rows = new ArrayList<>();
        rows.add(HEADER);
        rows.addAll(body);

        String out = getScriptArgs().length > 0
                ? getScriptArgs()[0]
                : "reports/win32_functions.tsv";
        Path path = Paths.get(out);
        File parent = path.toFile().getParentFile();
        if (parent != null) {
            parent.mkdirs();
        }
        Files.write(path, (String.join("\n", rows) + "\n")
                .getBytes(StandardCharsets.UTF_8));
        println("SurveyWin32Mfc: wrote " + (rows.size() - 1) + " rows to "
                + path.toAbsolutePath());
    }
}
