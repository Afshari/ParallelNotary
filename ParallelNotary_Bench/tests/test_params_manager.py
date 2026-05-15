import json
import pytest
import tempfile
from pathlib import Path
from utils.params_manager import ParamsManager


@pytest.fixture
def temp_params():
    data = {
        "file_sizes_kb": [1, 2, 10],
        "file_counts": [100, 1000, 10000],
        "batch_sizes": [10, 100, 500],
        "threads_per_block": [32, 64, 128],
        "exe_path": "../x64/Release/ParallelNotary.exe",
        "config_path": "../config.json",
        "input_dir": "../input",
        "output_dir": "../output",
        "staging_dir": "../staging",
        "signed_staging_dir": "../signed_staging",
        "results_file": "results.csv"
    }
    with tempfile.NamedTemporaryFile(mode="w", suffix=".json", delete=False) as f:
        json.dump(data, f)
        temp_path = f.name
    yield temp_path
    Path(temp_path).unlink()


@pytest.fixture
def manager(temp_params):
    m = ParamsManager(temp_params)
    m.load()
    return m


def test_load_returns_dict(manager):
    assert isinstance(manager.load(), dict)

def test_get_file_sizes(manager):
    assert manager.get_file_sizes() == [1, 2, 10]

def test_get_file_counts(manager):
    assert manager.get_file_counts() == [100, 1000, 10000]

def test_get_batch_sizes(manager):
    assert manager.get_batch_sizes() == [10, 100, 500]

def test_get_threads_per_block(manager):
    assert manager.get_threads_per_block() == [32, 64, 128]

def test_get_exe_path(manager):
    assert manager.get_exe_path() == "../x64/Release/ParallelNotary.exe"

def test_get_config_path(manager):
    assert manager.get_config_path() == "../config.json"

def test_get_input_dir(manager):
    assert manager.get_input_dir() == "../input"

def test_get_output_dir(manager):
    assert manager.get_output_dir() == "../output"

def test_get_results_file(manager):
    assert manager.get_results_file() == "results.csv"
    
def test_get_staging_dir(manager):
    assert manager.get_staging_dir() == "../staging"

def test_get_signed_staging_dir(manager):
    assert manager.get_signed_staging_dir() == "../signed_staging"