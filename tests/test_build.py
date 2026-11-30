import pathlib
import plistlib
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
import build


class PublicBuildTest(unittest.TestCase):
    def test_mac_product_verifies_the_plist_executable_as_arm64(self):
        with tempfile.TemporaryDirectory() as temp:
            src = pathlib.Path(temp)
            contents = src / "out" / build.OUTPUT_NAME / "Luxxle.app/Contents"
            contents.mkdir(parents=True)
            identity = {"CFBundleShortVersionString": "158.1.100.64", "CFBundleExecutable": "Luxxle"}
            (contents / "Info.plist").write_bytes(plistlib.dumps(identity))
            with patch.object(build, "run") as invoke, patch.object(build, "write_source_revision"):
                build.compile_browser(src, "mac", {"productVersion": "158.1.100.64"}, False)
            invoke.assert_any_call(["xcrun", "lipo", contents / "MacOS/Luxxle", "-verify_arch", "arm64"], src)

    def test_about_links_to_public_checkout_revision(self):
        with tempfile.TemporaryDirectory() as temp:
            root = pathlib.Path(temp).resolve()
            header = root / "brave/browser/ui/webui/settings/luxxle_developer_source.h"
            header.parent.mkdir(parents=True)
            first, second = "a" * 40, "b" * 40
            with patch.object(build, "run", side_effect=[s.encode("ascii") for s in (first, first, second)]):
                build.write_source_revision(root)
                self.assertIn("https://github.com/luxxle/luxxle-browser/tree/" + first, header.read_text())
                original_time = header.stat().st_mtime_ns
                build.write_source_revision(root)
                self.assertEqual(original_time, header.stat().st_mtime_ns)
                build.write_source_revision(root)
            self.assertIn("https://github.com/luxxle/luxxle-browser/tree/" + second, header.read_text())

    def test_layer_precedence_edits_renames_and_restore(self):
        with tempfile.TemporaryDirectory() as temp:
            base = pathlib.Path(temp).resolve()
            public, src, state = base / "project", base / "upstream", base / "state"
            for root in public, src, state:
                root.mkdir()
            subprocess.run(["git", "init", "--quiet", public], check=True)
            files = {"src/luxxle/windows_release.json": "version", "src/common.cc": "shared",
                     "platform/mac/src/common.cc": "mac", "src/added.cc": "new"}
            for path, data in files.items():
                dest = public / path
                dest.parent.mkdir(parents=True, exist_ok=True)
                dest.write_text(data)
            subprocess.run(["git", "-C", public, "add", "."], check=True)
            (src / "common.cc").write_text("upstream")
            (src / "remove.cc").write_text("restorable")
            with patch.object(build, "PROJECT", public):
                build.apply_overlay(src, state, "mac", ["remove.cc"])
                self.assertEqual((src / "common.cc").read_text(), "mac")
                self.assertFalse((src / "remove.cc").exists())
                build.apply_overlay(src, state, "windows", [])
                self.assertEqual((src / "common.cc").read_text(), "shared")
                self.assertEqual((src / "remove.cc").read_text(), "restorable")
                (public / "src/common.cc").write_text("updated")
                build.apply_overlay(src, state, "windows", [])
                self.assertEqual((src / "common.cc").read_text(), "updated")
                (public / "src/common.cc").unlink()
                (public / "src/added.cc").unlink()
                build.apply_overlay(src, state, "windows", [])
                self.assertEqual((src / "common.cc").read_text(), "upstream")
                self.assertFalse((src / "added.cc").exists())

    def test_private_build_environment_is_preserved(self):
        with tempfile.TemporaryDirectory() as temp:
            brave = pathlib.Path(temp)
            env = brave / ".env"
            original = "include_env=custom.env\n"
            env.write_text(original)
            with self.assertRaisesRegex(ValueError, "custom .env"):
                build.public_config(brave, "windows")
            self.assertEqual(env.read_text(), original)
            env.write_text("# Brave placeholder\n")
            build.public_config(brave, "windows")
            self.assertIn("is_brave_origin_branded=true", env.read_text())
            self.assertIn("chrome_win_x86/cipd", env.read_text())

    def test_manifest_cannot_remove_files_outside_checkout(self):
        with tempfile.TemporaryDirectory() as temp:
            base = pathlib.Path(temp).resolve()
            src, state = base / "src", base / "state"
            src.mkdir()
            state.mkdir()
            sentinel = base / "untouched"
            sentinel.write_text("keep")
            with patch.object(build, "source_files", return_value={}):
                with self.assertRaisesRegex(ValueError, "leaves the checkout"):
                    build.apply_overlay(src, state, "mac", ["../untouched"])
            self.assertEqual(sentinel.read_text(), "keep")


if __name__ == "__main__":
    unittest.main()
