"""TST-CORE-135: projects, parts, and files with names of every alphabet, on their way through all tools."""

import shutil

import pytest

import matrix as mx

NAMES = ["left arm", "Zoë's épaule", "大腿骨", "бедро", "فخذ", "हड्डी", "🦴", "it's \"quoted\" & <b>", "a" * 120]


@pytest.fixture(autouse=True)
def own_settings(tmp_path, monkeypatch, place):
    for name in ("CONFIG", "STATE", "CACHE"):
        monkeypatch.setenv(f"XDG_{name}_HOME", str(tmp_path / name.lower()))


@pytest.mark.parametrize("name", NAMES)
def test_TST_CORE_135_a_name_works_in_every_part(name, femur, femur_mesh, tmp_path, command):
    folder = tmp_path / name
    folder.mkdir()
    shape, mesh = folder / f"{name}.obj", folder / f"{name}.msh"
    shutil.copy(femur, shape)
    shutil.copy(femur_mesh.file, mesh)
    assert mx.convert(shape, folder / f"{name}.stl", unit="mm").triangles == mx.check(shape, unit="mm").triangles

    with mx.new(folder / name, name=name) as project:
        part = project.import_file(shape, units="mm", kind="bone")[0]
        part.name = name
        part.import_mesh(mesh).name = f"{name} mesh"
        study = project.add_study("stance", part, mesh=f"{name} mesh")
        study.name = f"{name} study"
        run = study.run()
        assert run[name].stress.max() > 0
        assert run.find("von Mises stress", largest=1)
        assert run.table(folder / f"{name}.csv", "stress").is_file()
        part.export(folder / f"{name}.step")
        part.tags = [name]
        where = project.folder

    shown = command("info", "--json", folder=where)
    assert shown.code == 0, shown.err
    assert {f"{name} study", name} <= {item["name"] for item in shown.json["items"]}
    assert command("results", f"{name} study", "--checks", folder=where).code == 0
    found = command("results", f"{name} study", "--picture", folder / f"{name}.png", "--size", "200 x 150", folder=where)
    assert found.code == 0 and (folder / f"{name}.png").read_bytes().startswith(b"\x89PNG")


def test_TST_CORE_135_two_equal_names(femur, tmp_path):
    with mx.new(tmp_path / "leg") as leg:
        for _ in range(2):
            leg.import_file(femur, units="mm", name="femur")
        with pytest.raises(mx.MatrixError) as wrong:
            leg["femur"].name = "thigh"
        assert wrong.value.code == "E-INPUT" and "part-1, part-2" in wrong.value.text and "ID" in wrong.value.fix
        leg["part-2"].name = "left femur"
        assert leg["femur"].id == "part-1"


@pytest.mark.parametrize("name", ["left arm", "a/b", "../a", "a" * 300])
def test_TST_CORE_135_names_of_studies_are_names_of_files(name, femur, tmp_path):
    with mx.new(tmp_path / "leg") as leg:
        leg.import_file(femur, units="mm", name="femur")
        with pytest.raises(mx.MatrixError) as wrong:
            leg.add_study(name, "femur")
        assert wrong.value.code == "E-INPUT" and "letters, digits" in wrong.value.fix or wrong.value.code == "E-DISK" and "too long" in wrong.value.text
        assert not list(leg.folder.glob("studies/*"))


@pytest.mark.parametrize("name", ["", "   ", "a\nb", "a\0b"])
def test_TST_CORE_135_names_that_nobody_can_use(name, femur, tmp_path):
    with mx.new(tmp_path / "leg") as leg:
        part = leg.import_file(femur, units="mm", name="femur")[0]
        with pytest.raises(mx.MatrixError) as wrong:
            part.name = name
        assert wrong.value.code == "E-INPUT" and wrong.value.fix
        assert part.name == "femur"
