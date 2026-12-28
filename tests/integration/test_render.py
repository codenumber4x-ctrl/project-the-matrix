"""One picture of a bone, from the project to the file, in Python and on the command line. It needs Mitsuba."""

import json
import re
import struct
import time
import zlib

import pytest
from conftest import fingerprint

import matrix as mx

SIZE = (96, 64)


@pytest.fixture
def front(femur, tmp_path):
    with mx.new(tmp_path / "leg") as project:
        project.import_file(femur, units="mm", kind="bone", name="femur")
        camera = project.add_camera("front")
        for name, value in {"width": SIZE[0], "height": SIZE[1], "rays": 8}.items():
            camera[f"quality.{name}"] = value
        yield camera


def png(path) -> tuple[tuple[int, int], int]:
    """Width and height, and how many different bytes the picture holds."""
    data = path.read_bytes()
    parts, at = [], 8
    while at < len(data):
        (length,) = struct.unpack(">I", data[at : at + 4])
        if data[at + 4 : at + 8] == b"IDAT":
            parts.append(data[at + 8 : at + 8 + length])
        at += length + 12
    return struct.unpack(">II", data[16:24]), len(set(zlib.decompress(b"".join(parts))))


def facts(picture) -> dict:
    return json.loads((picture.file / "picture.json").read_text())


def test_a_picture_is_made_saved_opened_and_made_again(front):
    steps = []
    first = front.render(say=lambda share, text: steps.append(share))
    assert png(first.path)[0] == SIZE
    assert png(first.path)[1] > 20  # neither empty nor of one colour
    assert steps == sorted(steps)
    assert len(steps) > 2
    assert sorted(one.name for one in first.file.iterdir()) == ["camera.yaml", "picture.exr", "picture.json", "picture.png"]
    record = facts(first)
    assert record["renderer"] == "mitsuba"
    assert re.match(r"3\.\d+\.\d+", record["version"])
    assert (record["rays"], record["seed"], record["size"]) == (8, 0, list(SIZE))

    folder, name = front._project.folder, first.name
    front._project.close()
    with mx.open(folder) as again:
        assert again[name].state == "ok"
        second = again.cameras["front"].render()
        # The time that it took is not part of the light.
        assert fingerprint(second.path) == fingerprint(again[name].path)


def test_more_light_gives_a_brighter_picture(front):
    before = facts(front.render())["picture"]["mean_light"]
    front["lights[1].strength"] = 0.8  # was 0.4, the sky
    assert facts(front.render())["picture"]["mean_light"] > 1.3 * before


def test_another_seed_gives_other_noise(front):
    first = front.render()
    front["quality.seed"] = 7
    assert fingerprint(front.render().path) != fingerprint(first.path)


def test_a_wrong_setting_of_mitsuba_is_named_before_the_work(front):
    front["own.mitsuba.integrator"] = {"type": "path", "max_dept": 3}
    with pytest.raises(mx.MatrixError, match="max_dept"):
        front.render()


def test_the_command_line_does_the_same(front, command):
    folder = front._project.folder
    front._project.close()
    done = command("render", "front", "--rays", 4, "--json", folder=folder)
    assert done.code == 0, done.out + done.err
    assert png(folder / done.json["picture"]["file"])[0] == SIZE


def test_stop_leaves_nothing_half_written(front):
    front["quality.rays"] = 200000  # would take many minutes
    folder = front._project.folder

    def say(share, text):
        if share > 0:
            raise KeyboardInterrupt

    begin = time.monotonic()
    with pytest.raises(KeyboardInterrupt):
        front.render(say=say)
    assert time.monotonic() - begin < 120
    assert not list(folder.glob("runs/*"))
    assert not list(front._project.pictures)
