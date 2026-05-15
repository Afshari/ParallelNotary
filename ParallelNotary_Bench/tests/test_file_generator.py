import os
import pytest
import tempfile
from pathlib import Path
from generate.file_generator import generate_invoices


@pytest.fixture
def temp_dir():
    with tempfile.TemporaryDirectory() as d:
        yield d


def test_generates_correct_number_of_files(temp_dir):
    generate_invoices(temp_dir, 10, file_size_kb=1)
    files = list(Path(temp_dir).glob("invoice_*.txt"))
    assert len(files) == 10


def test_files_are_named_correctly(temp_dir):
    generate_invoices(temp_dir, 3, file_size_kb=1)
    assert Path(temp_dir, "invoice_0001.txt").exists()
    assert Path(temp_dir, "invoice_0002.txt").exists()
    assert Path(temp_dir, "invoice_0003.txt").exists()


def test_files_do_not_exceed_target_size_1kb(temp_dir):
    generate_invoices(temp_dir, 5, file_size_kb=1)
    for f in Path(temp_dir).glob("invoice_*.txt"):
        assert os.path.getsize(f) <= 1024


def test_files_do_not_exceed_target_size_2kb(temp_dir):
    generate_invoices(temp_dir, 5, file_size_kb=2)
    for f in Path(temp_dir).glob("invoice_*.txt"):
        assert os.path.getsize(f) <= 2048


def test_files_do_not_exceed_target_size_10kb(temp_dir):
    generate_invoices(temp_dir, 5, file_size_kb=10)
    for f in Path(temp_dir).glob("invoice_*.txt"):
        assert os.path.getsize(f) <= 10240


def test_files_are_not_empty(temp_dir):
    generate_invoices(temp_dir, 5, file_size_kb=1)
    for f in Path(temp_dir).glob("invoice_*.txt"):
        assert os.path.getsize(f) > 0


def test_creates_output_dir_if_not_exists(temp_dir):
    new_dir = os.path.join(temp_dir, "new_subdir")
    generate_invoices(new_dir, 3, file_size_kb=1)
    assert Path(new_dir).exists()


def test_files_contain_invoice_content(temp_dir):
    generate_invoices(temp_dir, 3, file_size_kb=1)
    for f in Path(temp_dir).glob("invoice_*.txt"):
        content = f.read_text(encoding="utf-8")
        assert "Invoice Number:" in content
        assert "Customer:" in content
        
def test_start_index_generates_correct_filenames(temp_dir):
    generate_invoices(temp_dir, 3, file_size_kb=1, start_index=101)
    assert Path(temp_dir, "invoice_0101.txt").exists()
    assert Path(temp_dir, "invoice_0102.txt").exists()
    assert Path(temp_dir, "invoice_0103.txt").exists()


def test_start_index_does_not_create_earlier_files(temp_dir):
    generate_invoices(temp_dir, 3, file_size_kb=1, start_index=101)
    assert not Path(temp_dir, "invoice_0001.txt").exists()