"""Makes a picture from an order of the platform. Runs inside Mitsuba's own Python:
python render.py order.json answer.json

It prints one line of JSON for each step, so that others can follow. The picture appears only when it is whole. One
of many rays is made in rounds, and after each round the picture so far can be seen in preview.png.
"""

import json
import os
import sys
import time
from pathlib import Path

ROUNDS = 8  # at most


class RenderError(Exception):
    def __init__(self, code: str, text: str, fix: str):
        super().__init__(text)
        self.problem = {"code": code, "text": text, "fix": fix}


def tell(share: float, text: str) -> None:
    print(json.dumps({"share": round(share, 4), "text": text}), flush=True)


def start(variant: str, threads: int):
    """With one thread, loading a scene never ends, see docs/tool-checks/mitsuba.md."""
    library = Path(sys.prefix) / "lib" / "libLLVM-21.so"
    if library.exists():
        os.environ.setdefault("DRJIT_LIBLLVM_PATH", str(library))
    try:
        import drjit
        import mitsuba
    except ImportError as error:
        raise RenderError("E-MISSING", f"Mitsuba does not start: {error}", "Run: pixi install -e render") from None
    if variant not in mitsuba.variants():
        raise RenderError("E-INPUT", f"Mitsuba has no variant {variant}", f"Use one of: {', '.join(mitsuba.variants())}")
    if variant.startswith("cuda") and not drjit.has_backend(drjit.JitBackend.CUDA):
        raise RenderError("E-GPU", "This computer has no NVIDIA graphics card that Mitsuba can use", "Use llvm_ad_rgb")
    if variant.startswith("llvm") and not drjit.has_backend(drjit.JitBackend.LLVM):
        raise RenderError("E-LLVM", "Mitsuba cannot start its fast mode", "Install LLVM 18 or newer, or use scalar_rgb")
    drjit.set_thread_count(max(2, threads))
    mitsuba.set_variant(variant)
    return mitsuba


def transform(mi, steps: list[dict]):
    """The first step is done first."""
    whole = mi.ScalarTransform4f()
    for step in steps:
        ((kind, value),) = step.items()
        if kind == "look_at":
            one = mi.ScalarTransform4f().look_at(**value)
        elif kind == "rotate":
            one = mi.ScalarTransform4f().rotate(axis=value[:3], angle=value[3])
        elif kind == "matrix":
            one = mi.ScalarTransform4f([value[i : i + 4] for i in range(0, 16, 4)])
        elif kind in ("translate", "scale"):
            one = getattr(mi.ScalarTransform4f(), kind)(value)
        else:
            raise RenderError("E-INPUT", f"{kind} is no way to move a thing", "Use look_at, translate, scale, rotate, or matrix")
        whole = one @ whole
    return whole


def native(mi, value):
    """What JSON cannot say: a place in space, as {"transform": [...]}."""
    if isinstance(value, dict):
        if "transform" in value:
            return transform(mi, value["transform"])
        return {name: native(mi, one) for name, one in value.items()}
    return value


def save(mi, image, names: list[str], place: Path, exposure: float, note: dict) -> None:
    """The true light in .exr, and in .png what an eye would see. Written beside, and then put in place."""
    import numpy as np

    several = image.shape[2] > 4
    light = mi.Bitmap(image, mi.Bitmap.PixelFormat.MultiChannel, channel_names=names) if several else mi.Bitmap(image)
    seen = mi.Bitmap(np.ascontiguousarray(image[:, :, : 3 if image.shape[2] >= 3 else 1] * 2.0**exposure))
    seen = seen.convert(seen.pixel_format(), mi.Struct.Type.UInt8, srgb_gamma=True)
    for picture, ending in ((light, "exr"), (seen, "png")):
        for name, words in note.items():
            picture.metadata()[name] = str(words)
        beside = place.with_name(f".{place.name}.{ending}")
        picture.write(str(beside))
        os.replace(beside, place.with_name(f"{place.name}.{ending}"))


def clean_picture(mi, image):
    try:
        return mi.OptixDenoiser(image.shape[1::-1])(mi.TensorXf(image[:, :, :3])).numpy()
    except (RuntimeError, AttributeError, TypeError):
        raise RenderError("E-GPU", "Mitsuba can only remove noise with an NVIDIA graphics card",
                          "Leave the noise, and use more rays") from None  # fmt: skip


def rounds_of(rays: int, scene: dict) -> list[int]:
    """Other samplers than the plain one need all rays of a point at once."""
    if scene["camera"].get("sampler", {}).get("type", "independent") != "independent":
        return [rays]
    count = min(ROUNDS, max(1, rays // 4))
    return [rays // count + (i < rays % count) for i in range(count)]


def render(mi, order: dict) -> tuple:
    import numpy as np

    scene = mi.load_dict(native(mi, order["scene"]))
    total, done = None, 0
    film = scene.sensors()[0].film()
    names = ["R", "G", "B", *scene.integrator().aov_names(film)]
    for number, rays in enumerate(rounds_of(order["rays"], order["scene"])):
        image = np.array(mi.render(scene, spp=rays, seed=order["seed"] + number), dtype=np.float32)
        total = image * rays if total is None else total + image * rays
        done += rays
        if done < order["rays"]:
            save(mi, total / done, names, Path(order["folder"]) / "preview", order["exposure"], {})
        tell(done / order["rays"], f"{done} of {order['rays']} rays")
    return total / done, names


def light_of(image) -> dict:
    return {"mean_light": float(image[:, :, :3].mean()), "largest_light": float(image[:, :, :3].max())}


def make(mi, order: dict) -> dict:
    folder, begin = Path(order["folder"]), time.monotonic()
    tell(0.0, "Reading the scene")
    image, names = render(mi, order)
    save(mi, image, names, folder / "picture", order["exposure"], order["note"] | {"exposure": order["exposure"]})
    for ending in ("exr", "png"):
        (folder / f"preview.{ending}").unlink(missing_ok=True)
    return {"seconds": round(time.monotonic() - begin, 2), "layers": names[: image.shape[2]]} | light_of(image)


def make_from_file(mi, order: dict) -> dict:
    """A scene file of Mitsuba itself, with its own camera."""
    import numpy as np

    scene = mi.load_file(order["source"])
    given = {"spp": order["rays"]} if order["rays"] else {}
    image = np.array(mi.render(scene, seed=order["seed"], **given), dtype=np.float32)
    write_any(mi, mi.Bitmap(image), order["target"])
    return light_of(image) | {"size": [image.shape[1], image.shape[0]]}


def write_any(mi, picture, target: str) -> None:
    if not target.lower().endswith((".exr", ".pfm", ".hdr", ".rgbe")):
        picture = picture.convert(mi.Bitmap.PixelFormat.RGB, mi.Struct.Type.UInt8, srgb_gamma=True)
    picture.write(target)


def convert(mi, order: dict) -> dict:
    picture = mi.Bitmap(order["source"])
    write_any(mi, picture, order["target"])
    return {"size": [picture.width(), picture.height()]}


def clean_file(mi, order: dict) -> dict:
    import numpy as np

    write_any(mi, mi.Bitmap(clean_picture(mi, np.array(mi.Bitmap(order["source"]), dtype=np.float32))), order["target"])
    return {}


JOBS = {"make": make, "render": make_from_file, "convert": convert, "OptixDenoiser": clean_file}


def main(order_file: str, answer_file: str) -> None:
    order = json.loads(Path(order_file).read_text("utf-8"))
    try:
        mi = start(order["variant"], order["threads"])
        answer = JOBS[order["job"]](mi, order) | {"version": mi.__version__}
    except RenderError as error:
        answer = {"problem": error.problem}
    except (RuntimeError, ValueError, TypeError, KeyError, OSError) as error:
        words = " ".join(str(error).split())
        answer = {"problem": {"code": "E-RENDER", "text": f"Mitsuba cannot make this picture: {words[:600]}",
                              "fix": "Correct the material, light, or camera that it names"}}  # fmt: skip
    Path(answer_file).write_text(json.dumps(answer), "utf-8")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
