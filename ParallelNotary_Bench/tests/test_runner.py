import csv
import json
import pytest
import tempfile
import shutil
from pathlib import Path
from unittest.mock import patch, MagicMock


# helpers

@pytest.fixture
def temp_dirs():
    base = tempfile.mkdtemp()
    dirs = {
        "base":    Path(base),
        "input":   Path(base) / "input",
        "output":  Path(base) / "output",
        "staging": Path(base) / "staging",
    }
    for d in dirs.values():
        d.mkdir(parents=True, exist_ok=True)
    yield dirs
    shutil.rmtree(base)


@pytest.fixture
def temp_config(temp_dirs):
    config = {
        "file": {"max_file_size": 1024},
        "batch": {"batch_size": 250},
        "gpu": {"threads_per_block": 32},
        "paths": {
            "test_data_dir": "test_data",
            "output_dir": str(temp_dirs["output"]),
            "input_dir":  str(temp_dirs["input"]),
        }
    }
    path = temp_dirs["base"] / "config.json"
    path.write_text(json.dumps(config, indent=4))
    return path


@pytest.fixture
def temp_params(temp_dirs, temp_config):
    params = {
        "file_sizes_kb":     [1],
        "file_counts":       [5],
        "batch_sizes":       [10],
        "threads_per_block": [32],
        "exe_path":          str(temp_dirs["base"] / "FakeNotary.exe"),
        "config_path":       str(temp_config),
        "input_dir":         str(temp_dirs["input"]),
        "output_dir":        str(temp_dirs["output"]),
        "staging_dir":       str(temp_dirs["staging"]),
        "results_file":      str(temp_dirs["base"] / "results.csv"),
    }
    path = temp_dirs["base"] / "benchmark_params.json"
    path.write_text(json.dumps(params, indent=4))
    return path


def make_signed_files(output_dir: Path, count: int):
    for i in range(1, count + 1):
        (output_dir / f"invoice_{i:04d}.txt.signed").write_text("signed")


def make_report_csv(output_dir: Path, count: int, status: str = "pass"):
    path = output_dir / "report.csv"
    with open(path, "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=["filename", "status"])
        writer.writeheader()
        for i in range(1, count + 1):
            writer.writerow({
                "filename": f"invoice_{i:04d}.txt.signed",
                "status": status
            })


def fake_run_exe_side_effect(output_dir, count):
    def side_effect(exe_path, config_path, verify=False):
        if not verify:
            make_signed_files(Path(output_dir), count)
        else:
            make_report_csv(Path(output_dir), count, status="pass")
        return 1.23
    return side_effect


# tests

def test_results_csv_is_created(temp_dirs, temp_params):
    results_file = temp_dirs["base"] / "results.csv"
    count = 5

    with patch("benchmark.runner.run_exe",
               side_effect=fake_run_exe_side_effect(temp_dirs["output"], count)), \
         patch("benchmark.runner.generate_invoices") as mock_gen:

        mock_gen.side_effect = lambda d, n, s, start_index=1: [
            (Path(d) / f"invoice_{i:04d}.txt").write_text("x") for i in range(start_index, start_index + n)
        ]

        from benchmark.runner import run_benchmarks
        with patch("benchmark.runner.ParamsManager") as MockParams:
            _setup_mock_params(MockParams, temp_dirs, count)
            run_benchmarks()

    assert results_file.exists()


def test_results_csv_has_correct_headers(temp_dirs, temp_params):
    count = 5

    with patch("benchmark.runner.run_exe",
               side_effect=fake_run_exe_side_effect(temp_dirs["output"], count)), \
         patch("benchmark.runner.generate_invoices") as mock_gen:

        mock_gen.side_effect = lambda d, n, s, start_index=1: [
            (Path(d) / f"invoice_{i:04d}.txt").write_text("x") for i in range(start_index, start_index + n)
        ]

        from benchmark.runner import run_benchmarks
        with patch("benchmark.runner.ParamsManager") as MockParams:
            _setup_mock_params(MockParams, temp_dirs, count)
            run_benchmarks()

    results_file = temp_dirs["base"] / "results.csv"
    with open(results_file) as f:
        reader = csv.DictReader(f)
        headers = reader.fieldnames
    assert "file_count" in headers
    assert "sign_time_sec" in headers
    assert "verify_time_sec" in headers


def test_validate_sign_raises_on_missing_files(temp_dirs):
    from benchmark.runner import validate_sign
    make_signed_files(temp_dirs["output"], 3)
    with pytest.raises(RuntimeError, match="Signing validation failed"):
        validate_sign(str(temp_dirs["output"]), 5)


def test_validate_sign_passes_with_correct_files(temp_dirs):
    from benchmark.runner import validate_sign
    make_signed_files(temp_dirs["output"], 5)
    validate_sign(str(temp_dirs["output"]), 5)


def test_validate_verify_raises_on_missing_report(temp_dirs):
    from benchmark.runner import validate_verify
    with pytest.raises(RuntimeError, match="report.csv not found"):
        validate_verify(str(temp_dirs["output"]))


def test_validate_verify_raises_on_failed_status(temp_dirs):
    from benchmark.runner import validate_verify
    make_report_csv(temp_dirs["output"], 5, status="fail")
    with pytest.raises(RuntimeError, match="Verification failed"):
        validate_verify(str(temp_dirs["output"]))


def test_validate_verify_passes_on_all_pass(temp_dirs):
    from benchmark.runner import validate_verify
    make_report_csv(temp_dirs["output"], 5, status="pass")
    validate_verify(str(temp_dirs["output"]))


def test_clear_dir_removes_existing_files(temp_dirs):
    from benchmark.runner import clear_dir
    (temp_dirs["input"] / "test.txt").write_text("hello")
    clear_dir(str(temp_dirs["input"]))
    assert len(list(temp_dirs["input"].iterdir())) == 0


def test_clear_dir_creates_dir_if_not_exists(temp_dirs):
    from benchmark.runner import clear_dir
    new_dir = temp_dirs["base"] / "new_dir"
    clear_dir(str(new_dir))
    assert new_dir.exists()


def test_prepare_sign_run_copies_correct_count(temp_dirs):
    from benchmark.runner import prepare_sign_run
    for i in range(1, 11):
        (temp_dirs["staging"] / f"invoice_{i:04d}.txt").write_text("x")
    prepare_sign_run(
        str(temp_dirs["staging"]),
        str(temp_dirs["input"]),
        str(temp_dirs["output"]),
        5
    )
    assert len(list(temp_dirs["input"].glob("invoice_*.txt"))) == 5


def test_prepare_verify_run_raises_if_not_enough_files(temp_dirs):
    from benchmark.runner import prepare_verify_run
    make_signed_files(temp_dirs["output"], 3)
    with pytest.raises(RuntimeError, match="Not enough signed files"):
        prepare_verify_run(str(temp_dirs["output"]), 5)


def test_prepare_verify_run_passes_with_enough_files(temp_dirs):
    from benchmark.runner import prepare_verify_run
    make_signed_files(temp_dirs["output"], 10)
    prepare_verify_run(str(temp_dirs["output"]), 5)  # should not raise


# mock helper

def _setup_mock_params(MockParams, temp_dirs, count):
    instance = MockParams.return_value
    instance.load.return_value = {}
    instance.get_file_sizes.return_value = [1]
    instance.get_file_counts.return_value = [count]
    instance.get_batch_sizes.return_value = [10]
    instance.get_threads_per_block.return_value = [32]
    instance.get_staging_dir.return_value = str(temp_dirs["staging"])
    instance.get_input_dir.return_value = str(temp_dirs["input"])
    instance.get_output_dir.return_value = str(temp_dirs["output"])
    instance.get_exe_path.return_value = str(temp_dirs["base"] / "FakeNotary.exe")
    instance.get_config_path.return_value = str(temp_dirs["base"] / "config.json")
    instance.get_results_file.return_value = str(temp_dirs["base"] / "results.csv")