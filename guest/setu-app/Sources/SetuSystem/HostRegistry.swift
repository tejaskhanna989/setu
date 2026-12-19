// Reads the SetuGPU kext's `SetuHost` dictionary from the I/O Registry.
#if canImport(IOKit)
  import Foundation
  import IOKit

  public enum HostRegistry {
    /// The PC Setu runs on, or nil on a Mac or a Setu that does not report it.
    public static func read() -> HostInventory? {
      let service = IOServiceGetMatchingService(kIOMainPortDefault, IOServiceMatching("SetuGPU"))
      guard service != 0 else { return nil }
      defer { IOObjectRelease(service) }
      guard
        let value = IORegistryEntryCreateCFProperty(
          service, "SetuHost" as CFString, kCFAllocatorDefault, 0)?
          .takeRetainedValue() as? [String: Any]
      else { return nil }
      return HostInventory(properties: value)
    }
  }
#endif
