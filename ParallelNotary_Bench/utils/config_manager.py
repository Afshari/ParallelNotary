import json
from pathlib import Path
import os

class ConfigManager:
    def __init__(self, config_path: str):
        self.config_path = Path(config_path)
        self._original = None

    def load(self) -> dict:
        with open(self.config_path, "r") as f:
            return json.load(f)

    def save(self, config: dict):
        with open(self.config_path, "w") as f:
            json.dump(config, f, indent=4)

    def snapshot(self):
        """Save current state so we can restore it later."""
        self._original = json.dumps(self.load())

    def restore(self):
        """Restore config to the state before benchmarking."""
        if self._original is not None:
            with open(self.config_path, "w") as f:
                json.dump(json.loads(self._original), f, indent=4)
            self._original = None

    def set_max_file_size(self, value: int):
        config = self.load()
        config["file"]["max_file_size"] = value
        self.save(config)

    def set_batch_size(self, value: int):
        config = self.load()
        config["batch"]["batch_size"] = value
        self.save(config)

    def set_threads_per_block(self, value: int):
        config = self.load()
        config["gpu"]["threads_per_block"] = value
        self.save(config)

    def set_input_dir(self, value: str):
        config = self.load()
        config["paths"]["input_dir"] = Path(os.path.relpath(value, self.config_path.parent.resolve())).as_posix()
        self.save(config)

    def set_output_dir(self, value: str):
        config = self.load()
        config["paths"]["output_dir"] = Path(os.path.relpath(value, self.config_path.parent.resolve())).as_posix()
        self.save(config)

    
    def set_test_data_dir(self, value: str):
        config = self.load()
        config["paths"]["test_data_dir"] = value
        self.save(config)