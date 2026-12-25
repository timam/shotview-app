// Give the formats the user chose ShotView for back to Preview. macOS may ask to confirm each one.
import AppKit
import UniformTypeIdentifiers

func isShotView(_ identifier: String?) -> Bool {
    // Test copies add a suffix to the identifier.
    let name = identifier?.lowercased() ?? ""
    return name == "com.syncshot.shotview" || name.hasPrefix("com.syncshot.shotview.")
}

// Only this list tells a user's choice from a format that ShotView opens because no other app does.
let choices = UserDefaults(suiteName: "com.apple.LaunchServices/com.apple.launchservices.secure")?
    .array(forKey: "LSHandlers") as? [[String: Any]] ?? []
let workspace = NSWorkspace.shared
func opensInShotView(_ type: UTType) -> Bool {
    workspace.urlForApplication(toOpen: type).map { isShotView(Bundle(url: $0)?.bundleIdentifier) } ?? false
}
let types = choices.filter { isShotView($0["LSHandlerRoleAll"] as? String) }
    .compactMap { ($0["LSHandlerContentType"] as? String).flatMap { UTType($0) } }
    .filter(opensInShotView)
guard !types.isEmpty else { exit(0) }
guard let preview = workspace.urlForApplication(withBundleIdentifier: "com.apple.Preview") else {
    print("Preview was not found, so your default apps stay as they are.")
    exit(0)
}

for type in types {
    let name = type.preferredFilenameExtension?.uppercased() ?? type.identifier
    print("Giving \(name) back to Preview. If macOS asks, confirm it.")
    fflush(stdout)
    let answered = DispatchSemaphore(value: 0)
    workspace.setDefaultApplication(at: preview, toOpen: type) { _ in answered.signal() }
    // Never leave the installer hanging on an unanswered window.
    _ = answered.wait(timeout: .now() + 60)
    if opensInShotView(type) {
        print("\(name) still opens in ShotView.")
    }
}
