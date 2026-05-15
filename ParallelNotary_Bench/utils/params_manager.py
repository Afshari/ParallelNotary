import json
from pathlib import Path


class ParamsManager:
    def __init__(self, params_path: str):
        self.params_path = Path(params_path)
        self._data = None

    def load(self) -> dict:
        with open(self.params_path, "r") as f:
            self._data = json.load(f)
        return self._data

    def get_file_sizes(self) -> list:
        return self._data["file_sizes_kb"]

    def get_file_counts(self) -> list:
        return self._data["file_counts"]

    def get_batch_sizes(self) -> list:
        return self._data["batch_sizes"]

    def get_threads_per_block(self) -> list:
        return self._data["threads_per_block"]

    def get_exe_path(self) -> str:
        return self._data["exe_path"]

    def get_config_path(self) -> str:
        return self._data["config_path"]

    def get_input_dir(self) -> str:
        return self._data["input_dir"]

    def get_output_dir(self) -> str:
        return self._data["output_dir"]

    def get_results_file(self) -> str:
        return self._data["results_file"]
    
    def get_staging_dir(self) -> str:
        return self._data["staging_dir"]

    def get_signed_staging_dir(self) -> str:
        return self._data["signed_staging_dir"]