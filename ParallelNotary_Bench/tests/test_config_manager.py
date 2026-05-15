import json
import pytest
import tempfile
from pathlib import Path
from utils.config_manager import ConfigManager


@pytest.fixture
def temp_config():
    data = {
        "file": {"max_file_size": 1024},
        "batch": {"batch_size": 250},
        "gpu": {"threads_per_block": 32},
        "paths": {
            "test_data_dir": "test_data",
            "output_dir": "output",
            "input_dir": "input"
        }
    }
    with tempfile.NamedTemporaryFile(mode="w", suffix=".json", delete=False) as f:
        json.dump(data, f)
        temp_path = f.name
    yield temp_path
    Path(temp_path).unlink()


@pytest.fixture
def manager(temp_config):
    return ConfigManager(temp_config)


def test_load_returns_dict(manager):
    assert isinstance(manager.load(), dict)

def test_set_max_file_size(manager):
    manager.set_max_file_size(2048)
    assert manager.load()["file"]["max_file_size"] == 2048

def test_set_batch_size(manager):
    manager.set_batch_size(500)
    assert manager.load()["batch"]["batch_size"] == 500

def test_set_threads_per_block(manager):
    manager.set_threads_per_block(64)
    assert manager.load()["gpu"]["threads_per_block"] == 64

def test_set_input_dir(tmp_path):
    config_path = tmp_path / "config.json"
    config_path.write_text('{"paths": {"input_dir": "input", "output_dir": "output", "test_data_dir": "test_data"}, "file": {"max_file_size": 1024}, "batch": {"batch_size": 5}, "gpu": {"threads_per_block": 32}}')
    manager = ConfigManager(str(config_path))
    manager.set_input_dir(str(tmp_path / "new_input"))
    assert manager.load()["paths"]["input_dir"] == "new_input"

def test_set_output_dir(tmp_path):
    config_path = tmp_path / "config.json"
    config_path.write_text('{"paths": {"input_dir": "input", "output_dir": "output", "test_data_dir": "test_data"}, "file": {"max_file_size": 1024}, "batch": {"batch_size": 5}, "gpu": {"threads_per_block": 32}}')
    manager = ConfigManager(str(config_path))
    manager.set_output_dir(str(tmp_path / "new_output"))
    assert manager.load()["paths"]["output_dir"] == "new_output"
        
def test_set_test_data_dir(manager):
    manager.set_test_data_dir("new_test_data")
    assert manager.load()["paths"]["test_data_dir"] == "new_test_data"

def test_snapshot_and_restore(manager):
    manager.snapshot()
    manager.set_batch_size(999)
    manager.set_threads_per_block(128)
    manager.restore()
    config = manager.load()
    assert config["batch"]["batch_size"] == 250
    assert config["gpu"]["threads_per_block"] == 32

def test_restore_without_snapshot_does_not_crash(manager):
    original = manager.load()
    manager.restore()
    assert manager.load() == original