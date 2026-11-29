"""Execute portable examples; external research experiments are documented separately."""
from pathlib import Path
import subprocess
import pytest
from test_runtime import ROOT, RUNNER, PLUGIN


@pytest.mark.parametrize('name', ['simple_radio', 'encoders', 'smoke_test', 'test_qupa', 'test', 'arena_qupas', 'qupas_camara', 'qupa_sandbox'])
def test_example_runs_and_resets(name):
    result = subprocess.run([str(RUNNER), str(PLUGIN), str(ROOT/'examples/experiments'/f'{name}.argos'), 'normal'],
                            cwd=ROOT / "examples/experiments", capture_output=True, text=True, timeout=30)
    output = result.stdout + result.stderr
    assert result.returncode == 0, output
    assert 'RUNTIME_OK' in output, output
    assert 'error' not in output.lower(), output


def test_runtime_model_material_exists():
    model = ROOT / 'src/simulator/models/qupa.obj'
    material = ROOT / 'src/simulator/models/qupa.mtl'
    assert model.is_file() and material.is_file()
    assert 'mtllib qupa.mtl' in model.read_text()


def test_manual_and_public_layout():
    assert {p.name for p in (ROOT/'src').iterdir() if p.is_dir()} == {'control_interface', 'simulator'}
    assert not list((ROOT/'examples/controllers').glob('*/'))
    assert (ROOT/'docs/manual_qupa.md').is_file()
