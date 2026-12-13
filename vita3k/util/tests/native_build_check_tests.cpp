#include "native_build_check.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

using game_frontend::NativeBuildStatus;
using game_frontend::check_native_build;

namespace {

int failures = 0;

void check(bool cond, const char *msg) {
    if (!cond) {
        std::cerr << "FAIL: " << msg << "\n";
        failures++;
    }
}

void write_file(const fs::path &path, const std::string &contents) {
    fs::create_directories(path.parent_path());
    fs::ofstream out(path, std::ios::binary | std::ios::trunc);
    out << contents;
}

} // namespace

int main() {
    const fs::path root = fs::temp_directory_path() / "vita3k_native_build_check_tests";
    boost::system::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);

    constexpr uint32_t ABI = 2;

    // 1. No setup/native-build.json -> NoManifest (dev build)
    check(check_native_build(root, "ss-delta", ABI) == NativeBuildStatus::NoManifest,
        "missing manifest returns NoManifest");

    const std::string manifest_json = R"({
  "schema": 1,
  "platform": "windows",
  "abi": 2,
  "native_build_sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
  "modules": {
    "eboot": {
      "target": "eboot",
      "filename": "ssd_aot_eboot.dll",
      "sha256": "1111111111111111111111111111111111111111111111111111111111111111"
    },
    "libc": {
      "target": "libc",
      "filename": "ssd_aot_libc.dll",
      "sha256": "2222222222222222222222222222222222222222222222222222222222222222"
    }
  }
})";
    write_file(root / "setup" / "native-build.json", manifest_json);

    // 2. Manifest exists, build.json missing -> NeedsUpdate
    check(check_native_build(root, "ss-delta", ABI) == NativeBuildStatus::NeedsUpdate,
        "missing build.json returns NeedsUpdate");

    // 3. Legacy build.json (exe_sha256 only) -> NeedsUpdate
    write_file(root / "ss-delta" / "build.json", R"({"exe_sha256": "deadbeef"})");
    check(check_native_build(root, "ss-delta", ABI) == NativeBuildStatus::NeedsUpdate,
        "legacy build.json returns NeedsUpdate");

    // 4. Complete matching build.json + module files -> UpToDate
    write_file(root / "ssd_aot_eboot.dll", "eboot-bytes");
    write_file(root / "ssd_aot_libc.dll", "libc-bytes");
    const std::string good_build = R"({
  "schema": 2,
  "abi": 2,
  "native_build_sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
  "modules": {
    "ssd_aot_eboot.dll": { "size": 11, "input_sha256": "1111111111111111111111111111111111111111111111111111111111111111" },
    "ssd_aot_libc.dll": { "size": 10, "input_sha256": "2222222222222222222222222222222222222222222222222222222222222222" }
  }
})";
    write_file(root / "ss-delta" / "build.json", good_build);
    check(check_native_build(root, "ss-delta", ABI) == NativeBuildStatus::UpToDate,
        "matching build.json and modules returns UpToDate");

    // 5. ABI mismatch -> NeedsUpdate
    check(check_native_build(root, "ss-delta", ABI + 1) == NativeBuildStatus::NeedsUpdate,
        "ABI mismatch returns NeedsUpdate");

    // 6. Truncated module file -> NeedsUpdate
    write_file(root / "ssd_aot_eboot.dll", "short");
    check(check_native_build(root, "ss-delta", ABI) == NativeBuildStatus::NeedsUpdate,
        "truncated module returns NeedsUpdate");
    write_file(root / "ssd_aot_eboot.dll", "eboot-bytes");

    // 7. Missing module file -> NeedsUpdate
    fs::remove(root / "ssd_aot_libc.dll", ec);
    check(check_native_build(root, "ss-delta", ABI) == NativeBuildStatus::NeedsUpdate,
        "missing module returns NeedsUpdate");
    write_file(root / "ssd_aot_libc.dll", "libc-bytes");

    // 8. Incomplete flag -> NeedsUpdate
    write_file(root / "ss-delta" / "build.json", R"({
  "schema": 2,
  "incomplete": true,
  "abi": 2,
  "native_build_sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
  "modules": {
    "ssd_aot_eboot.dll": { "size": 11, "input_sha256": "1111111111111111111111111111111111111111111111111111111111111111" },
    "ssd_aot_libc.dll": { "size": 10, "input_sha256": "2222222222222222222222222222222222222222222222222222222222222222" }
  }
})");
    check(check_native_build(root, "ss-delta", ABI) == NativeBuildStatus::NeedsUpdate,
        "incomplete build.json returns NeedsUpdate");

    fs::remove_all(root, ec);
    if (failures) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "PASS native_build_check_tests\n";
    return 0;
}
