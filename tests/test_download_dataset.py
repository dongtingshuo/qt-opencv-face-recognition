import tempfile
import unittest
import zipfile
from pathlib import Path

from download_dataset import safe_extract


class SafeExtractTests(unittest.TestCase):
    def test_extracts_regular_member(self):
        with tempfile.TemporaryDirectory() as temp_dir:
            root = Path(temp_dir)
            archive_path = root / "dataset.zip"
            destination = root / "output"
            with zipfile.ZipFile(archive_path, "w") as archive:
                archive.writestr("att_faces/s1/1.pgm", b"sample")

            with zipfile.ZipFile(archive_path) as archive:
                safe_extract(archive, destination)

            self.assertEqual(
                (destination / "att_faces" / "s1" / "1.pgm").read_bytes(),
                b"sample",
            )

    def test_rejects_parent_traversal(self):
        with tempfile.TemporaryDirectory() as temp_dir:
            root = Path(temp_dir)
            archive_path = root / "dataset.zip"
            destination = root / "output"
            with zipfile.ZipFile(archive_path, "w") as archive:
                archive.writestr("../escape.txt", b"unsafe")

            with zipfile.ZipFile(archive_path) as archive:
                with self.assertRaises(ValueError):
                    safe_extract(archive, destination)

            self.assertFalse((root / "escape.txt").exists())


if __name__ == "__main__":
    unittest.main()
