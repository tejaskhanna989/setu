// swift-tools-version: 5.9
import PackageDescription

let package = Package(
  name: "Setu",
  platforms: [.macOS(.v13)],
  products: [.executable(name: "Setu", targets: ["Setu"])],
  targets: [
    .target(name: "SetuSystem"),
    .executableTarget(name: "Setu", dependencies: ["SetuSystem"]),
    .testTarget(name: "SetuSystemTests", dependencies: ["SetuSystem"]),
  ]
)
