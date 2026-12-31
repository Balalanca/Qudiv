"""Execute each demonstration with a new Jupyter kernel, without modifying files."""
from pathlib import Path
import nbformat
from nbclient import NotebookClient

for path in sorted((Path(__file__).resolve().parents[2] / "notebooks").glob("*.ipynb")):
    notebook = nbformat.read(path, as_version=4)
    nbformat.validate(notebook)
    NotebookClient(notebook, timeout=180, kernel_name="python3").execute()
    print(path.name, "passed")
