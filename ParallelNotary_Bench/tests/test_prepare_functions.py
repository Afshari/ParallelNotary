import pytest
import tempfile
import shutil
from pathlib import Path
from unittest.mock import patch
import benchmark.runner as runner


# fixtures

@pytest.fixture
def temp_dirs():
    base = tempfile.mkdtemp()
    dirs = {
        "staging": Path(base) / "staging",
        "input":   Path(base) / "input",
        "output":  Path(base) / "output",
    }
    for d in dirs.values():
        d.mkdir(parents=True, exist_ok=True)
    yield dirs
    shutil.rmtree(base)


def make_files(directory: Path, count: int, size_bytes: int, prefix: int = 1):
    """Create fake invoice files of exact size."""
    for i in range(prefix, prefix + count):
        f = directory / f"invoice_{i:04d}.txt"
        f.write_text("x" * size_bytes)


# prepare_staging tests

class TestPrepareStaging:

    def test_generates_files_when_staging_is_empty(self, temp_dirs):
        with patch("benchmark.runner.generate_invoices") as mock_gen:
            runner.prepare_staging(str(temp_dirs["staging"]), 10, 1)
            mock_gen.assert_called_once_with(
                str(temp_dirs["staging"]), 10, 1, start_index=1
            )

    def test_skips_when_enough_files_correct_size(self, temp_dirs):
        make_files(temp_dirs["staging"], 10, 1024)
        with patch("benchmark.runner.generate_invoices") as mock_gen:
            runner.prepare_staging(str(temp_dirs["staging"]), 10, 1)
            mock_gen.assert_not_called()

    def test_skips_when_more_than_enough_files(self, temp_dirs):
        make_files(temp_dirs["staging"], 15, 1024)
        with patch("benchmark.runner.generate_invoices") as mock_gen:
            runner.prepare_staging(str(temp_dirs["staging"]), 10, 1)
            mock_gen.assert_not_called()

    def test_generates_missing_files_when_not_enough(self, temp_dirs):
        make_files(temp_dirs["staging"], 5, 1024)
        with patch("benchmark.runner.generate_invoices") as mock_gen:
            runner.prepare_staging(str(temp_dirs["staging"]), 10, 1)
            mock_gen.assert_called_once_with(
                str(temp_dirs["staging"]), 5, 1, start_index=6
            )

    def test_clears_and_regenerates_when_wrong_size(self, temp_dirs):
        # Create 2KB files when we want 1KB
        make_files(temp_dirs["staging"], 10, 2048)
        with patch("benchmark.runner.generate_invoices") as mock_gen, \
             patch("benchmark.runner.clear_dir") as mock_clear:
            runner.prepare_staging(str(temp_dirs["staging"]), 10, 1)
            mock_clear.assert_called_once()
            mock_gen.assert_called_once_with(
                str(temp_dirs["staging"]), 10, 1
            )

    def test_empty_staging_no_wrong_size_flag(self, temp_dirs):
        # Empty dir should not trigger wrong_size path
        with patch("benchmark.runner.generate_invoices") as mock_gen:
            runner.prepare_staging(str(temp_dirs["staging"]), 5, 1)
            mock_gen.assert_called_once()


# prepare_sign_run tests

class TestPrepareSignRun:

    def test_always_clears_output_dir(self, temp_dirs):
        make_files(temp_dirs["staging"], 10, 1024)
        make_files(temp_dirs["output"], 5, 1024)
        runner.prepare_sign_run(
            str(temp_dirs["staging"]),
            str(temp_dirs["input"]),
            str(temp_dirs["output"]),
            5
        )
        assert len(list(temp_dirs["output"].glob("invoice_*.txt"))) == 0

    def test_copies_files_when_input_is_empty(self, temp_dirs):
        make_files(temp_dirs["staging"], 10, 1024)
        runner.prepare_sign_run(
            str(temp_dirs["staging"]),
            str(temp_dirs["input"]),
            str(temp_dirs["output"]),
            5
        )
        assert len(list(temp_dirs["input"].glob("invoice_*.txt"))) == 5

    def test_skips_copy_when_input_has_correct_count_and_size(self, temp_dirs):
        make_files(temp_dirs["staging"], 10, 1024)
        make_files(temp_dirs["input"], 5, 1024)
        with patch("benchmark.runner.shutil") as mock_shutil:
            runner.prepare_sign_run(
                str(temp_dirs["staging"]),
                str(temp_dirs["input"]),
                str(temp_dirs["output"]),
                5
            )
            mock_shutil.copy.assert_not_called()

    def test_copies_missing_files_when_input_has_less(self, temp_dirs):
        make_files(temp_dirs["staging"], 10, 1024)
        make_files(temp_dirs["input"], 3, 1024)
        runner.prepare_sign_run(
            str(temp_dirs["staging"]),
            str(temp_dirs["input"]),
            str(temp_dirs["output"]),
            5
        )
        assert len(list(temp_dirs["input"].glob("invoice_*.txt"))) == 5

    def test_removes_extra_files_when_input_has_more(self, temp_dirs):
        make_files(temp_dirs["staging"], 10, 1024)
        make_files(temp_dirs["input"], 10, 1024)
        runner.prepare_sign_run(
            str(temp_dirs["staging"]),
            str(temp_dirs["input"]),
            str(temp_dirs["output"]),
            5
        )
        assert len(list(temp_dirs["input"].glob("invoice_*.txt"))) == 5

    def test_clears_input_and_copies_when_wrong_size(self, temp_dirs):
        make_files(temp_dirs["staging"], 10, 1024)
        # Input has wrong size files (2KB instead of 1KB)
        make_files(temp_dirs["input"], 5, 2048)
        runner.prepare_sign_run(
            str(temp_dirs["staging"]),
            str(temp_dirs["input"]),
            str(temp_dirs["output"]),
            5
        )
        input_files = sorted(temp_dirs["input"].glob("invoice_*.txt"))
        assert len(input_files) == 5
        # Files should now be correct size (from staging)
        assert abs(input_files[0].stat().st_size - 1024) <= 32

    def test_handles_empty_staging(self, temp_dirs):
        # Staging is empty — should not crash
        runner.prepare_sign_run(
            str(temp_dirs["staging"]),
            str(temp_dirs["input"]),
            str(temp_dirs["output"]),
            5
        )
        assert len(list(temp_dirs["input"].glob("invoice_*.txt"))) == 0