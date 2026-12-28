"""Exercise installation from the real, already built Linux release."""

import importlib.util
from pathlib import Path
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("linux_desktop", ROOT / "tools/linux_desktop.py")
desktop = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(desktop)


class DesktopInstallationTests(unittest.TestCase):
    def test_guide_matches_the_public_instructions(self):
        with tempfile.TemporaryDirectory() as directory:
            package = Path(directory)
            desktop.install_guide(package)
            for suffix in ("", ".pt-BR", ".es"):
                guide = package / "usr/share/doc/vm8-studio" / f"README{suffix}.md"
                self.assertEqual(guide.read_bytes(), (ROOT / f"HOW_TO_USE{suffix}.md").read_bytes())
                self.assertEqual(guide.stat().st_mode & 0o777, 0o644)

    def test_missing_or_empty_guide_stops_packaging(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            package = root / "package"
            with mock.patch.object(desktop, "ROOT", root):
                with self.assertRaises(FileNotFoundError):
                    desktop.install_guide(package)
                (root / "HOW_TO_USE.md").write_text("  \n")
                with self.assertRaisesRegex(ValueError, "first-run guide"):
                    desktop.install_guide(package)
                (root / "HOW_TO_USE.md").write_text("English")
                (root / "HOW_TO_USE.pt-BR.md").write_text("Portuguese")
                with self.assertRaises(FileNotFoundError):
                    desktop.install_guide(package)
                (root / "HOW_TO_USE.es.md").write_text("")
                with self.assertRaisesRegex(ValueError, "HOW_TO_USE.es"):
                    desktop.install_guide(package)
            self.assertFalse(package.exists())

    def test_failed_write_preserves_launcher_and_removes_temporary_file(self):
        with tempfile.TemporaryDirectory(prefix="vm8-write-test-") as directory:
            entry = Path(directory) / "vm8-studio.desktop"
            entry.write_text("original launcher")
            with self.assertRaises(UnicodeEncodeError):
                desktop.write_file(entry, "invalid UTF-8: \ud800")
            self.assertEqual(entry.read_text(), "original launcher")
            self.assertEqual(list(entry.parent.iterdir()), [entry])

    def test_failed_replacement_preserves_launcher_and_removes_temporary_file(self):
        with tempfile.TemporaryDirectory(prefix="vm8-replace-test-") as directory:
            entry = Path(directory) / "vm8-studio.desktop"
            entry.write_text("original launcher")
            with mock.patch.object(Path, "replace", side_effect=OSError("replacement failed")):
                with self.assertRaisesRegex(OSError, "replacement failed"):
                    desktop.write_file(entry, "new launcher")
            self.assertEqual(entry.read_text(), "original launcher")
            self.assertEqual(list(entry.parent.iterdir()), [entry])

    def test_real_installation_and_repeat_preserve_one_release(self):
        if not desktop.APPIMAGE.is_file():
            self.skipTest("Build the Studio AppImage before testing its installation.")
        with tempfile.TemporaryDirectory(prefix="vm8-install-test-") as directory:
            data = Path(directory) / "data with spaces"
            entry = desktop.install_user(desktop.APPIMAGE, data)
            releases = list((data / desktop.APP_ID).iterdir())
            self.assertEqual(len(releases), 1)
            launcher = releases[0] / "AppRun"
            original_inode = launcher.stat().st_ino
            self.assertTrue(launcher.is_file())
            self.assertTrue((data / "icons/hicolor/scalable/apps/vm8-studio.svg").is_file())
            self.assertIn("Name=VM8 Studio\n", entry.read_text())
            self.assertIn("StartupWMClass=Vm8-studio\n", entry.read_text())
            packaged_png = releases[0] / "vm8-studio.png"
            installed_png = data / "icons/hicolor/256x256/apps/vm8-studio.png"
            self.assertEqual(installed_png.read_bytes(), packaged_png.read_bytes())
            self.assertIn(f"Icon={installed_png}\n", entry.read_text())
            self.assertIn('Exec="', entry.read_text())
            self.assertNotIn(str(ROOT / "build"), entry.read_text())
            repeated_entry = desktop.install_user(desktop.APPIMAGE, data)
            self.assertEqual(repeated_entry, entry)
            self.assertEqual(launcher.stat().st_ino, original_inode)
            self.assertEqual(list((data / desktop.APP_ID).iterdir()), releases)

    def test_existing_unmanaged_launcher_is_preserved(self):
        if not desktop.APPIMAGE.is_file():
            self.skipTest("Build the Studio AppImage before testing its installation.")
        with tempfile.TemporaryDirectory(prefix="vm8-preserve-test-") as directory:
            data = Path(directory)
            entry = data / "applications/vm8-studio.desktop"
            entry.parent.mkdir()
            original = "[Desktop Entry]\nName=Existing custom launcher\n"
            entry.write_text(original)
            with self.assertRaisesRegex(ValueError, "Preserving an existing launcher"):
                desktop.install_user(desktop.APPIMAGE, data)
            self.assertEqual(entry.read_text(), original)
            self.assertFalse((data / desktop.APP_ID).exists())

    def test_exec_paths_reject_desktop_field_codes(self):
        with self.assertRaisesRegex(ValueError, "installation path"):
            desktop.desktop_entry("/tmp/profile%f/AppRun", "/tmp/icon.svg")

    def test_reject_invalid_appimage_before_executing_it(self):
        with tempfile.TemporaryDirectory(prefix="vm8-invalid-test-") as directory:
            temporary = Path(directory)
            image = temporary / "invalid.AppImage"
            image.write_text("This is not an executable VM8 release.\n")
            with self.assertRaisesRegex(ValueError, "AppImage"):
                desktop.extract_image(image, temporary)
            self.assertFalse((temporary / "studio.AppImage").exists())

    def test_package_readable_without_touching_external_link_targets(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            staging = root / "package"
            app = staging / "bin"
            app.mkdir(parents=True, mode=0o700)
            executable = app / "runner"
            executable.write_text("#!/bin/sh")
            executable.chmod(0o700)
            data = staging / "guide"
            data.write_text("Guide")
            data.chmod(0o600)
            external = root / "outside"
            external.write_text("Private")
            external.chmod(0o600)
            (staging / "link").symlink_to(external)
            desktop.set_package_modes(staging)
            for path in (staging, app, executable):
                self.assertEqual(path.stat().st_mode & 0o777, 0o755)
            self.assertEqual(data.stat().st_mode & 0o777, 0o644)
            self.assertEqual(external.stat().st_mode & 0o777, 0o600)

    def test_reject_invalid_package_version(self):
        with self.assertRaisesRegex(ValueError, "package version"):
            desktop.build_deb(desktop.APPIMAGE, "1.0\nDepends: unrelated-package")


if __name__ == "__main__":
    unittest.main()
