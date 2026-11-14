import CoreMIDI
import Foundation
// Usage: mon [inquire]  — logs every message from LCXL3 sources; "inquire" sends F0 7E 7F 06 01 F7 to both LCXL3 inputs.
setvbuf(stdout, nil, _IOLBF, 0)
func name(_ e: MIDIEndpointRef) -> String { var s: Unmanaged<CFString>?; MIDIObjectGetStringProperty(e, kMIDIPropertyDisplayName, &s); return (s?.takeRetainedValue() as String?) ?? "?" }
var client = MIDIClientRef(); MIDIClientCreate("lcxl3mon" as CFString, nil, nil, &client)
var inPort = MIDIPortRef()
var sysex: [String: [UInt8]] = [:]
let t0 = Date()
MIDIInputPortCreateWithBlock(client, "in" as CFString, &inPort) { listPtr, srcRef in
  let srcName = srcRef.map { Unmanaged<NSString>.fromOpaque($0).takeUnretainedValue() as String } ?? "?"
  for p in listPtr.unsafeSequence() {
    let n = Int(p.pointee.length)
    let bytes = withUnsafeBytes(of: p.pointee.data) { Array($0.prefix(n)) }
    var i = 0
    if var buf = sysex[srcName] {
      while i < bytes.count && bytes[i] != 0xF7 { buf.append(bytes[i]); i += 1 }
      if i < bytes.count { buf.append(0xF7); i += 1; sysex[srcName] = nil; print(String(format: "%8.3f", Date().timeIntervalSince(t0)), "[\(srcName)]", "SYSEX " + buf.map{String(format:"%02X",$0)}.joined(separator:" ")) } else { sysex[srcName] = buf; continue }
    }
    while i < bytes.count {
      if bytes[i] == 0xF0 && !bytes[i...].contains(0xF7) { sysex[srcName] = Array(bytes[i...]); break }
      let st = bytes[i]; var desc = ""; var len = 1
      if st == 0xF0 { let e = bytes[i...].firstIndex(of: 0xF7) ?? bytes.count - 1; len = e - i + 1; desc = "SYSEX " + bytes[i...e].map{String(format:"%02X",$0)}.joined(separator:" ") }
      else if st >= 0x80 { let ch = Int(st & 0x0F) + 1; let hi = st & 0xF0; len = (hi == 0xC0 || hi == 0xD0) ? 2 : (st >= 0xF8 ? 1 : 3); let d1 = i+1 < bytes.count ? bytes[i+1] : 0, d2 = i+2 < bytes.count ? bytes[i+2] : 0
        switch hi { case 0xB0: desc = "CC ch\(ch) #\(d1) = \(d2)"; case 0x90: desc = "NoteOn ch\(ch) n\(d1) v\(d2)"; case 0x80: desc = "NoteOff ch\(ch) n\(d1) v\(d2)"; case 0xC0: desc = "PC ch\(ch) \(d1)"; default: desc = String(format: "%02X %02X %02X", st, d1, d2) } }
      else { desc = String(format: "data %02X", st) }
      print(String(format: "%8.3f", Date().timeIntervalSince(t0)), "[\(srcName)]", desc); i += len
    }
  }
}
for i in 0..<MIDIGetNumberOfSources() { let e = MIDIGetSource(i); let n = name(e); if n.contains("LCXL3") { MIDIPortConnectSource(inPort, e, Unmanaged.passRetained(n as NSString).toOpaque()); print("listening:", n) } }
if CommandLine.arguments.contains("inquire") {
  var out = MIDIPortRef(); MIDIOutputPortCreate(client, "out" as CFString, &out)
  for i in 0..<MIDIGetNumberOfDestinations() { let e = MIDIGetDestination(i); let n = name(e); guard n.hasSuffix("MIDI In") || n.hasSuffix("DAW In"), n.contains("LCXL3") else { continue }
    let bytes: [UInt8] = [0xF0,0x7E,0x7F,0x06,0x01,0xF7]
    var pl = MIDIPacketList(); let pk = MIDIPacketListInit(&pl); _ = MIDIPacketListAdd(&pl, 1024, pk, 0, bytes.count, bytes); MIDISend(out, e, &pl); print("sent inquiry ->", n) }
}
// "send <port suffix> <hex bytes...>": e.g. send "DAW In" B7 1E 00
if let k = CommandLine.arguments.firstIndex(of: "send"), k + 2 < CommandLine.arguments.count {
  let suffix = CommandLine.arguments[k+1]; let bytes = CommandLine.arguments[(k+2)...].compactMap { UInt8($0, radix: 16) }
  var out = MIDIPortRef(); MIDIOutputPortCreate(client, "out2" as CFString, &out)
  for i in 0..<MIDIGetNumberOfDestinations() { let e = MIDIGetDestination(i); let n = name(e); guard n.contains("LCXL3"), n.hasSuffix(suffix) else { continue }
    var pl = MIDIPacketList(); let pk = MIDIPacketListInit(&pl); _ = MIDIPacketListAdd(&pl, 1024, pk, 0, bytes.count, bytes); MIDISend(out, e, &pl); print("sent ->", n, bytes.map{String(format:"%02X",$0)}.joined(separator:" ")) }
}
RunLoop.main.run()
