// Ghidra headless: FaultPc.java <pc> [pc...]  (game offsets, base 0, as printed by [fault-pcs] game+...)
// Prints containing function, size, callers and a short decompilation (first 40 lines).
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import ghidra.program.model.symbol.*;
public class FaultPc extends GhidraScript {
  // Project without auto-analysis: walk back to the int3 padding before the PC and create the function there.
  Function MakeFunc(Address ad) throws Exception {
    Address a = ad;
    for (int i = 0; i < 0x20000; i++) {
      Address p = a.subtract(1);
      if ((getByte(p) & 0xff) == 0xcc && (getByte(p.subtract(1)) & 0xff) == 0xcc && (a.getOffset() & 0xf) == 0) break;
      a = p;
    }
    disassemble(a);
    Function f = getFunctionAt(a);
    if (f == null) f = createFunction(a, null);
    if (f != null && !f.getBody().contains(ad)) { disassemble(ad); }
    return f;
  }
  public void run() throws Exception {
    DecompInterface d = new DecompInterface(); d.openProgram(currentProgram);
    for (String a: getScriptArgs()) {
      Address ad = toAddr(a.replace("game+",""));
      Function f = getFunctionContaining(ad);
      if (f == null) f = MakeFunc(ad);
      Instruction ins = getInstructionAt(ad);
      println("#### PC "+ad+"  ins: "+(ins==null?"?":ins.toString()));
      if (f == null) { println("  SIN FUNCION"); continue; }
      println("  func "+f.getName()+" @ "+f.getEntryPoint()+" size "+f.getBody().getNumAddresses());
      int n=0;
      for (Reference r: getReferencesTo(f.getEntryPoint())) {
        Function c = getFunctionContaining(r.getFromAddress());
        println("  caller "+r.getFromAddress()+" "+(c==null?"?":c.getName()+"@"+c.getEntryPoint()));
        if (++n>=8) break;
      }
      DecompileResults r = d.decompileFunction(f, 60, monitor);
      if (!r.decompileCompleted()) { println("  decomp error "+r.getErrorMessage()); continue; }
      String[] lines = r.getDecompiledFunction().getC().split("\n");
      // Skip the local declarations: print the body (first 50 non-empty lines after them).
      int i = 0;
      while (i < lines.length && !lines[i].trim().equals("{")) i++;
      while (i + 1 < lines.length && lines[i + 1].matches("^\\s+[A-Za-z_][A-Za-z0-9_ *\\[\\]]*;\\s*$")) i++;
      int shown = 0;
      for (i++; i < lines.length && shown < 50; i++) { if (lines[i].trim().isEmpty()) continue; println("  | "+lines[i]); shown++; }
    }
  }
}
