<!-- Written by build_modules.py from source/. Change the source, not this page. -->

# Data records

What passes between modules, and where it is kept. Every value with a physical meaning is a
`Quantity`, so its unit travels with it.

## Project

Everything about one robot and its studies. **Kept in:** project.yaml

| Field | Type |
|---|---|
| `id` | `ProjectId` |
| `name` | `str` |
| `format` | `int` |
| `units` | `UnitSet` |
| `parts` | `list[Part]` |
| `joints` | `list[Joint]` |
| `devices` | `list[Device]` |
| `studies` | `list[StudyId]` |
| `parameters` | `list[Parameter]` |
| `axes` | `list[Axes]` |
| `comments` | `list[Comment]` |
| `views` | `list[SavedView]` |
| `about` | `dict` |
| `lock` | `Path` |

## Part

One body. **Kept in:** scene/robot/

| Field | Type |
|---|---|
| `id` | `PartId` |
| `name` | `str` |
| `source` | `Path` |
| `surface` | `Surface` |
| `exact_shape` | `bool` |
| `material` | `str` |
| `detail` | `DetailLevel` |
| `regions` | `list[RegionId]` |
| `suppressed` | `bool` |
| `tags` | `list[str]` |
| `private` | `bool` |

## Region

A named set of faces or elements, such as biceps.origin. **Kept in:** project.yaml

| Field | Type |
|---|---|
| `id` | `RegionId` |
| `name` | `str` |
| `part` | `PartId` |
| `faces` | `FaceSet` |

## Joint

How two parts are joined. **Kept in:** project.yaml

| Field | Type |
|---|---|
| `id` | `ItemId` |
| `a` | `PartId` |
| `b` | `PartId` |
| `kind` | `JointKind` |
| `axis` | `AxesId` |
| `limits` | `Range` |
| `stiffness` | `Quantity` |
| `friction` | `float` |

## Robot

What a robot file holds. **Kept in:** scene/robot/

| Field | Type |
|---|---|
| `name` | `str` |
| `parts` | `list[Part]` |
| `joints` | `list[Joint]` |
| `not_read` | `list[str]` |

## SceneData

What a scene file holds. **Kept in:** scene/environment/

| Field | Type |
|---|---|
| `layer` | `LayerId` |
| `objects` | `list[ItemId]` |
| `lights` | `list[Light]` |
| `cameras` | `list[CameraId]` |
| `looks` | `int` |
| `unit` | `Unit` |
| `up` | `str` |

## SurfaceInfo

One surface and its material. **Kept in:** scene/

| Field | Type |
|---|---|
| `item` | `ItemId` |
| `area` | `m2` |
| `material` | `str` |
| `closed` | `bool` |

## Gap

What a scene still lacks. **Kept in:** import report

| Field | Type |
|---|---|
| `item` | `ItemId` |
| `missing` | `str` |
| `needed_for` | `list[Physics]` |
| `suggestion` | `str` |

## Suggestion

A proposed value. **Kept in:** none

| Field | Type |
|---|---|
| `material` | `str` |
| `reason` | `str` |
| `certainty` | `float` |

## Material

Values for every kind of physics. **Kept in:** materials/NAME.yaml

| Field | Type |
|---|---|
| `name` | `str` |
| `version` | `int` |
| `density` | `Quantity` |
| `mechanical` | `dict` |
| `thermal` | `dict` |
| `optical` | `dict` |
| `acoustic` | `dict` |
| `friction` | `dict` |
| `valid_for` | `dict` |
| `sources` | `list[str]` |
| `private` | `bool` |

## Quantity

A number with its unit. **Kept in:** anywhere

| Field | Type |
|---|---|
| `value` | `float` |
| `unit` | `Unit` |
| `uncertainty` | `float` |
| `source` | `str` |

## Mesh

A shape split into elements. **Kept in:** cache/MESH.vtkhdf

| Field | Type |
|---|---|
| `id` | `MeshId` |
| `part` | `PartId` |
| `points` | `Array` |
| `elements` | `Array` |
| `kind` | `str` |
| `order` | `int` |
| `regions` | `list[RegionId]` |
| `fibres` | `FibreField` |
| `fingerprint` | `Hash` |

## MeshOptions

How to mesh. **Kept in:** project.yaml

| Field | Type |
|---|---|
| `mesher` | `ToolName` |
| `size` | `Quantity` |
| `near_size` | `dict` |
| `max_move` | `Quantity` |
| `order` | `int` |
| `layers` | `Layers` |
| `all_settings` | `dict` |

## Layers

Thin layers at a surface. **Kept in:** project.yaml

| Field | Type |
|---|---|
| `count` | `int` |
| `first` | `Quantity` |
| `growth` | `float` |

## Quality

How good a mesh is. **Kept in:** cache, beside the mesh

| Field | Type |
|---|---|
| `elements` | `int` |
| `inverted` | `int` |
| `worst_shape` | `float` |
| `smallest_angle` | `float` |
| `surface_error` | `Quantity` |
| `worst` | `list[int]` |

## FibreField

Direction of muscle fibres. **Kept in:** with the mesh

| Field | Type |
|---|---|
| `mesh` | `MeshId` |
| `directions` | `Array` |

## FibreFacts

Measured fibres. **Kept in:** none

| Field | Type |
|---|---|
| `length` | `Quantity` |
| `angle` | `Quantity` |

## Study

What to calculate, and in which order. **Kept in:** studies/NAME.yaml

| Field | Type |
|---|---|
| `id` | `StudyId` |
| `name` | `str` |
| `steps` | `list[Step]` |
| `coupling` | `list[Group]` |
| `outputs` | `list[Output]` |
| `probes` | `list[Probe]` |
| `resources` | `Limits` |

## Step

One solver doing one job. **Kept in:** studies/NAME.yaml

| Field | Type |
|---|---|
| `id` | `str` |
| `solver` | `ToolName` |
| `physics` | `list[Physics]` |
| `regions` | `list[RegionId]` |
| `conditions` | `list[Condition]` |
| `end` | `Quantity` |
| `after` | `list[str]` |
| `settings` | `dict` |

## Condition

A hold, load, contact, or stopping rule. **Kept in:** studies/NAME.yaml

| Field | Type |
|---|---|
| `kind` | `str` |
| `where` | `RegionId` |
| `value` | `Quantity` |
| `parameter` | `str` |
| `axes` | `AxesId` |
| `over_time` | `Curve` |
| `native_name` | `str` |

## Group

Steps solved together. **Kept in:** studies/NAME.yaml

| Field | Type |
|---|---|
| `steps` | `list[str]` |
| `fields` | `list[FieldName]` |
| `limit` | `float` |
| `tries` | `int` |

## RunPlan

Jobs in order. **Kept in:** runs/ID/plan.json

| Field | Type |
|---|---|
| `study` | `StudyId` |
| `jobs` | `list[Step]` |
| `reuse` | `list[RunId]` |
| `estimate` | `Estimate` |

## Estimate

What a run will need. **Kept in:** runs/ID/plan.json

| Field | Type |
|---|---|
| `time` | `Quantity` |
| `memory` | `Quantity` |
| `disk` | `Quantity` |
| `graphics_memory` | `Quantity` |
| `certainty` | `str` |

## Limits

What a run may use. **Kept in:** studies/NAME.yaml

| Field | Type |
|---|---|
| `cores` | `int` |
| `memory` | `Quantity` |
| `time` | `Quantity` |
| `gpus` | `int` |

## RunOptions

Choices at the start of a run. **Kept in:** runs/ID/settings.yaml

| Field | Type |
|---|---|
| `place` | `ClusterId` |
| `limits` | `Limits` |
| `note` | `str` |

## RunInfo

One finished or running run. **Kept in:** runs/ID/run.json

| Field | Type |
|---|---|
| `id` | `RunId` |
| `study` | `StudyId` |
| `state` | `str` |
| `times` | `list[s]` |
| `fields` | `list[FieldName]` |
| `origin` | `Origin` |
| `parent` | `RunId` |

## Origin

How a result was made. **Kept in:** runs/ID/origin.json

| Field | Type |
|---|---|
| `settings` | `Tree` |
| `inputs` | `dict[Path, Hash]` |
| `tools` | `dict[ToolName, str]` |
| `computer` | `Computer` |
| `seeds` | `list[int]` |
| `date` | `str` |

## RunEvent

Something worth knowing during a run. **Kept in:** runs/ID/events.jsonl

| Field | Type |
|---|---|
| `time` | `s` |
| `kind` | `str` |
| `text` | `str` |

## Progress

How a run is doing. **Kept in:** runs/ID/progress.jsonl

| Field | Type |
|---|---|
| `run` | `RunId` |
| `time` | `s` |
| `end` | `s` |
| `step` | `int` |
| `residual` | `float` |
| `memory` | `Quantity` |
| `left` | `Quantity` |
| `message` | `str` |

## StepResult

Result of one step. **Kept in:** none

| Field | Type |
|---|---|
| `time` | `s` |
| `solved` | `bool` |
| `tries` | `int` |
| `fields` | `Fields` |
| `residual` | `float` |

## Field

Values over a body. **Kept in:** runs/ID/results.vtkhdf

| Field | Type |
|---|---|
| `name` | `FieldName` |
| `unit` | `Unit` |
| `mesh` | `MeshId` |
| `place` | `point\|element` |
| `values` | `Array` |
| `time` | `s` |

## Fields

Several fields at one moment. **Kept in:** runs/ID/results.vtkhdf

| Field | Type |
|---|---|
| `time` | `s` |
| `items` | `dict[FieldName, Field]` |

## Signal

Values over time. **Kept in:** runs/ID/signals.h5

| Field | Type |
|---|---|
| `id` | `SignalId` |
| `unit` | `Unit` |
| `rate` | `Hz` |
| `start` | `s` |
| `values` | `Array` |

## Image

Light at each point of a sensor. **Kept in:** runs/ID/*.exr

| Field | Type |
|---|---|
| `width` | `int` |
| `height` | `int` |
| `channels` | `list[str]` |
| `unit` | `str` |
| `values` | `Array` |
| `kind` | `quick\|picture\|measurement` |

## SpikeTrains

Times of nerve pulses. **Kept in:** runs/ID/signals.h5

| Field | Type |
|---|---|
| `fibres` | `list[Fibre]` |
| `times` | `list[Array]` |

## Fibre

One nerve fibre. **Kept in:** devices/

| Field | Type |
|---|---|
| `kind` | `SA1\|RA\|PC\|low\|medium\|high` |
| `place` | `Point` |
| `length` | `Quantity` |

## EarModel

One ear: the kind of each link and all its values. **Kept in:** devices/NAME.yaml

| Field | Type |
|---|---|
| `name` | `str` |
| `side` | `left\|right` |
| `links` | `dict[str, str]` |
| `values` | `dict[str, Quantity]` |
| `species` | `dict[str, str]` |
| `tables` | `dict[str, Curve]` |
| `fibres` | `list[Fibre]` |
| `known_failures` | `list[Comparison]` |
| `private` | `bool` |

## EarResult

What one ear made of a sound. **Kept in:** runs/ID/signals.h5

| Field | Type |
|---|---|
| `eardrum` | `Signal` |
| `stirrup` | `Signal` |
| `membrane` | `Fields` |
| `voltage` | `Signal` |
| `rate` | `Signal` |
| `spikes` | `SpikeTrains` |
| `brain` | `Signal` |
| `warnings` | `list[Problem]` |

## Senses

What the rule receives. **Kept in:** runs/ID/signals.h5

| Field | Type |
|---|---|
| `time` | `s` |
| `eyes` | `dict[str, Image]` |
| `ears` | `dict[str, Signal]` |
| `touch` | `SpikeTrains` |
| `muscles` | `Signal` |
| `sent` | `s` |
| `arrived` | `s` |

## MuscleCommand

What the rule gives. **Kept in:** runs/ID/signals.h5

| Field | Type |
|---|---|
| `time` | `s` |
| `values` | `dict[MuscleId, float]` |

## WorldMoment

One saved moment of the world. **Kept in:** runs/ID/moments/

| Field | Type |
|---|---|
| `time` | `s` |
| `robot` | `Pose` |
| `senses` | `Senses` |
| `command` | `MuscleCommand` |
| `zones` | `dict[ItemId, Zone]` |
| `checkpoint` | `CheckpointId` |

## Device

A sensor or actuator. **Kept in:** devices/NAME.yaml

| Field | Type |
|---|---|
| `id` | `ItemId` |
| `kind` | `str` |
| `where` | `RegionId` |
| `density` | `Density` |
| `circuit` | `Circuit` |
| `delay` | `Quantity` |
| `private` | `bool` |

## Circuit

Parts and wires. **Kept in:** devices/NAME.yaml

| Field | Type |
|---|---|
| `parts` | `list[dict]` |
| `wires` | `list[list[str]]` |
| `input` | `str` |
| `output` | `str` |

## MotorPool

Motor neurons of one muscle. **Kept in:** devices/NAME.yaml

| Field | Type |
|---|---|
| `count` | `int` |
| `slowest` | `Hz` |
| `fastest` | `Hz` |
| `strongest` | `float` |

## Lens

A lens made of surfaces. **Kept in:** devices/NAME.yaml

| Field | Type |
|---|---|
| `surfaces` | `list[dict]` |
| `opening` | `Quantity` |
| `wavelengths` | `list[Quantity]` |

## LensData

What a lens does to light. **Kept in:** cache/

| Field | Type |
|---|---|
| `focal_length` | `Quantity` |
| `blur` | `Array` |
| `distortion` | `Array` |
| `loss` | `Array` |

## Light

A lamp. **Kept in:** scene/lights.usda

| Field | Type |
|---|---|
| `kind` | `str` |
| `strength` | `Quantity` |
| `colour` | `Curve` |
| `pose` | `Pose` |
| `for_looks_only` | `bool` |

## Feature

One thing a tool can do. **Kept in:** catalogue/TOOL.json

| Field | Type |
|---|---|
| `tool` | `ToolName` |
| `name` | `str` |
| `kind` | `function\|setting\|part` |
| `group` | `str` |
| `settings` | `list[Setting]` |
| `label` | `Available\|Tested\|Validated` |
| `manual` | `str` |

## Setting

One setting of a feature. **Kept in:** catalogue/TOOL.json

| Field | Type |
|---|---|
| `name` | `str` |
| `type` | `str` |
| `unit` | `Unit` |
| `default` | `Any` |
| `limits` | `Range` |
| `choices` | `list[str]` |
| `help` | `str` |

## Catalogue

All features of one tool. **Kept in:** catalogue/TOOL.json

| Field | Type |
|---|---|
| `tool` | `ToolName` |
| `version` | `str` |
| `features` | `list[Feature]` |

## CallResult

Answer of one tool function. **Kept in:** runs/ID/calls.jsonl

| Field | Type |
|---|---|
| `tool` | `ToolName` |
| `version` | `str` |
| `function` | `str` |
| `values` | `dict` |
| `output` | `Any` |
| `files` | `list[Path]` |

## ToolState

One tool on this computer. **Kept in:** user folder

| Field | Type |
|---|---|
| `name` | `ToolName` |
| `version` | `str` |
| `state` | `installed\|missing\|broken\|own` |
| `path` | `Path` |
| `licence` | `str` |
| `size` | `Quantity` |

## ToolEnv

How to start a tool. **Kept in:** user folder

| Field | Type |
|---|---|
| `tool` | `ToolName` |
| `folder` | `Path` |
| `start` | `list[str]` |
| `variables` | `dict` |

## Cluster

A cluster. **Kept in:** user folder, clusters/NAME.yaml

| Field | Type |
|---|---|
| `name` | `ClusterId` |
| `host` | `str` |
| `scheduler` | `str` |
| `scratch` | `Path` |
| `container` | `str` |
| `partitions` | `dict` |
| `account` | `str` |

## Computer

What a computer has. **Kept in:** runs/ID/origin.json

| Field | Type |
|---|---|
| `cores` | `int` |
| `memory` | `Quantity` |
| `disk` | `Quantity` |
| `gpus` | `list[str]` |
| `system` | `str` |

## JobState

One cluster job. **Kept in:** runs/ID/jobs.json

| Field | Type |
|---|---|
| `id` | `JobId` |
| `state` | `str` |
| `reason` | `str` |
| `node` | `str` |

## Command

One change to the project. **Kept in:** history.jsonl

| Field | Type |
|---|---|
| `name` | `str` |
| `inputs` | `dict` |
| `from` | `window\|cli\|python` |
| `time` | `str` |

## ChangeSet

What changed, with the way back. **Kept in:** history.jsonl

| Field | Type |
|---|---|
| `before` | `Tree` |
| `after` | `Tree` |
| `items` | `list[ItemId]` |

## Result

Answer of a command. **Kept in:** none

| Field | Type |
|---|---|
| `ok` | `bool` |
| `change` | `ChangeSet` |
| `problems` | `list[Problem]` |

## Problem

Something to fix. **Kept in:** none

| Field | Type |
|---|---|
| `level` | `stop\|warn\|note` |
| `item` | `ItemId` |
| `text` | `str` |
| `fix` | `str` |
| `code` | `str` |

## MatrixError

A fault. **Kept in:** runs/ID/error.json

| Field | Type |
|---|---|
| `code` | `str` |
| `what` | `str` |
| `where` | `str` |
| `cause` | `str` |
| `next` | `list[Action]` |
| `log` | `Path` |

## Action

A step to try. **Kept in:** none

| Field | Type |
|---|---|
| `text` | `str` |
| `command` | `Command` |
| `window` | `str` |

## ImportReport

What an import did. **Kept in:** geometry/, beside the original

| Field | Type |
|---|---|
| `read` | `list[ItemId]` |
| `changed` | `list[str]` |
| `lost` | `list[str]` |
| `gaps` | `list[Gap]` |
| `unit` | `Unit` |

## ExportReport

What an export did. **Kept in:** beside the new file

| Field | Type |
|---|---|
| `files` | `list[Path]` |
| `lost` | `list[str]` |
| `private_left_out` | `list[ItemId]` |

## ImportOptions

Choices for an import. **Kept in:** none

| Field | Type |
|---|---|
| `unit` | `Unit` |
| `up` | `str` |
| `join_parts` | `bool` |
| `keep_names` | `bool` |
| `load_detail_near` | `bool` |

## ExportOptions

Choices for an export. **Kept in:** none

| Field | Type |
|---|---|
| `unit` | `Unit` |
| `up` | `str` |
| `with_robot` | `bool` |
| `time` | `Range` |
| `binary` | `bool` |

## ShapeProblem

A fault in a shape. **Kept in:** none

| Field | Type |
|---|---|
| `kind` | `hole\|crossing\|overlap\|gap\|flipped` |
| `place` | `Point` |
| `size` | `Quantity` |

## RepairOptions

Limits for a repair. **Kept in:** none

| Field | Type |
|---|---|
| `largest_hole` | `Quantity` |
| `max_move` | `Quantity` |
| `by_hand` | `bool` |

## RepairReport

What a repair did. **Kept in:** history.jsonl

| Field | Type |
|---|---|
| `fixed` | `list[ShapeProblem]` |
| `left` | `list[ShapeProblem]` |
| `change` | `Change` |

## Change

A difference. **Kept in:** none

| Field | Type |
|---|---|
| `what` | `str` |
| `before` | `Any` |
| `after` | `Any` |
| `largest_move` | `Quantity` |
| `volume_change` | `float` |

## Equation

The user's own PDE or ODE. **Kept in:** studies/NAME.yaml

| Field | Type |
|---|---|
| `text` | `str` |
| `unknowns` | `dict` |
| `parameters` | `dict[str, Parameter]` |
| `conditions` | `list[Condition]` |

## OdeSystem

Equations ready to solve. **Kept in:** none

| Field | Type |
|---|---|
| `states` | `list[str]` |
| `function` | `Callable` |
| `events` | `list[Callable]` |

## Parameter

A named value. Used in any field, varied by sweeps, and found by fits. **Kept in:** project.yaml

| Field | Type |
|---|---|
| `name` | `str` |
| `text` | `str` |
| `value` | `Quantity` |
| `unit` | `Unit` |
| `meaning` | `str` |
| `low` | `float` |
| `high` | `float` |
| `source` | `str` |

## Influence

How much a parameter matters. **Kept in:** none

| Field | Type |
|---|---|
| `parameter` | `str` |
| `share` | `float` |

## FitResult

Found values. **Kept in:** runs/ID/fit.json

| Field | Type |
|---|---|
| `values` | `dict[str, Quantity]` |
| `ranges` | `dict[str, Range]` |
| `linked` | `list[str]` |
| `certain` | `bool` |

## Comparison

Model against data. **Kept in:** runs/ID/comparison.json

| Field | Type |
|---|---|
| `error` | `float` |
| `over_time` | `Curve` |
| `in_range` | `float` |
| `limit` | `float` |
| `passed` | `bool` |

## PictureError

Render against photograph. **Kept in:** runs/ID/comparison.json

| Field | Type |
|---|---|
| `map` | `Image` |
| `mean` | `float` |
| `edges` | `float` |
| `colour` | `float` |

## Balance

Does everything add up?. **Kept in:** runs/ID/checks.json

| Field | Type |
|---|---|
| `in` | `Quantity` |
| `out` | `Quantity` |
| `difference` | `float` |
| `passed` | `bool` |

## Convergence

Answer against mesh size. **Kept in:** runs/ID/checks.json

| Field | Type |
|---|---|
| `sizes` | `list[m]` |
| `values` | `list[float]` |
| `order` | `float` |
| `error` | `float` |

## Card

Facts about a library item. **Kept in:** library/ITEM/card.yaml

| Field | Type |
|---|---|
| `name` | `str` |
| `size` | `list[m]` |
| `licence` | `str` |
| `source` | `str` |
| `changes` | `list[str]` |
| `surfaces` | `dict` |
| `complete` | `dict` |

## Plugin

An extension. **Kept in:** plugin.yaml

| Field | Type |
|---|---|
| `name` | `str` |
| `version` | `str` |
| `licence` | `str` |
| `adds` | `list[PluginKind]` |
| `permissions` | `list[str]` |
| `private` | `bool` |

## ChangeEvent

Tells the window what changed. **Kept in:** none

| Field | Type |
|---|---|
| `command` | `Command` |
| `items` | `list[ItemId]` |

## Motion

Recorded movement. **Kept in:** scene/

| Field | Type |
|---|---|
| `joints` | `list[str]` |
| `times` | `Array` |
| `angles` | `Array` |

## Axes

Local axes that move with a part. **Kept in:** project.yaml

| Field | Type |
|---|---|
| `id` | `AxesId` |
| `name` | `str` |
| `on` | `PartId` |
| `made_from` | `str` |
| `pose` | `Pose` |

## Comment

A note on an item or a moment. **Kept in:** project.yaml

| Field | Type |
|---|---|
| `on` | `ItemId` |
| `text` | `str` |
| `time` | `s` |
| `show` | `bool` |
| `done` | `bool` |
| `private` | `bool` |

## SavedView

What to show and from where. **Kept in:** views.yaml

| Field | Type |
|---|---|
| `name` | `str` |
| `camera` | `Pose` |
| `hidden` | `list[ItemId]` |
| `style` | `str` |
| `colours` | `str` |
| `time` | `s` |

## Selection

Chosen items. **Kept in:** none, or a named region

| Field | Type |
|---|---|
| `kind` | `PickKind` |
| `items` | `list[ItemId]` |
| `faces` | `FaceSet` |

## SelectRule

One rule for a selection. **Kept in:** with the named region

| Field | Type |
|---|---|
| `by` | `size\|direction\|material\|name\|number\|quality` |
| `value` | `str` |

## Snap

Steps for placing. **Kept in:** user settings

| Field | Type |
|---|---|
| `grid` | `Quantity` |
| `angle` | `Quantity` |
| `on_surface` | `bool` |

## ContactPair

Two surfaces that may touch. **Kept in:** studies/NAME.yaml

| Field | Type |
|---|---|
| `a` | `RegionId` |
| `b` | `RegionId` |
| `gap` | `Quantity` |
| `suggested` | `str` |
| `friction` | `Quantity` |

## RefreshReport

What a changed file did to the project. **Kept in:** geometry/, beside the original

| Field | Type |
|---|---|
| `changed` | `list[ItemId]` |
| `kept` | `list[RegionId]` |
| `unsure` | `list[RegionId]` |
| `lost` | `list[RegionId]` |

## MissingFile

A file that is gone. **Kept in:** none

| Field | Type |
|---|---|
| `path` | `Path` |
| `used_by` | `list[ItemId]` |
| `fingerprint` | `Hash` |
| `found` | `Path` |

## Output

One value to store. **Kept in:** studies/NAME.yaml

| Field | Type |
|---|---|
| `name` | `FieldName` |
| `tool` | `ToolName` |
| `where` | `RegionId` |
| `every` | `Quantity` |
| `size` | `Quantity` |
| `needed_by` | `list[str]` |

## Probe

One value to follow live. **Kept in:** studies/NAME.yaml

| Field | Type |
|---|---|
| `name` | `str` |
| `field` | `FieldName` |
| `where` | `RegionId` |
| `stop_if` | `Range` |

## Found

One place found by its value. **Kept in:** none

| Field | Type |
|---|---|
| `place` | `Point` |
| `element` | `int` |
| `time` | `s` |
| `value` | `Quantity` |

## Short names

| Kind | Names |
|---|---|
| Fixed IDs | `ProjectId`, `ItemId`, `PartId`, `RegionId`, `MeshId`, `MuscleId`, `SensorId`, `CameraId`, `SceneId`, `LayerId`, `StudyId`, `RunId`, `CheckpointId`, `JobId`, `ProcessId`, `SignalId`, `DatasetId`, `ClusterId`, `HistoryId`, `FilterId`, `SourceId`, `PlotId`, `TestId`, `AxesId` |
| Names | `ToolName`, `FieldName`, `PageName`, `ActionName`, `KeySequence`, `FileKind` |
| Choices | `ImportKind`, `PickKind`, `JointKind`, `ActuatorKind`, `PluginKind`, `Physics`, `DetailLevel`, `Zone`, `Level`, `Unit`, `UnitSet`, `Dimension`, `Density` |
| Basic values | `Path`, `Hash`, `Array`, `Range`, `Curve`, `Point`, `Pose`, `Box`, `Transform`, `Polyline`, `Grid`, `Surface`, `FaceSet`, `Pixels`, `ScreenPoint`, `ScreenArea`, `Tree`, `Filter`, `Goal`, `Token`, `Lock`, `Channel`, `LocalAddress`, `Output`, `JsonSchema`, `XmlNode`, `ItemEnv`, `Expression` |
| Inside one module | `Form`, `PageState`, `EngineLink`, `Listener`, `CommandInfo`, `OpenResult`, `RawProject`, `Autosave`, `Item`, `GeometryJob`, `GeometryResult`, `ImportData`, `PackageOptions`, `ToolState`, `TestResult`, `DeviceStep`, `Rule`, `QuickModel`, `ChronoSystem`, `MitsubaScene`, `PdeProblem`, `Data`, `Run`, `World`, `Callable`, `Iterator`, `Any` |
