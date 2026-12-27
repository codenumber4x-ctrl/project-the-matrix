# 0021. BodyParts3D for tests

**Status:** proposed. A suggested change to the plan.

**Problem:** Tests need real shapes with known sizes. Z-Anatomy needs Blender to read it, and does
not state the size of its parts.

**Options:** Z-Anatomy only; BodyParts3D, the scans that Z-Anatomy came from; both.

**Choice:** Both. Z-Anatomy stays the reference body. Tests use BodyParts3D.

**Reason:** It holds 2,234 shapes as plain OBJ files, so no Blender is needed. Each file states its
own volume and size, which gives an independent check of our reader and our measuring.

**Licence:** CC BY 4.0, according to its README of 2025. The credit is: "BodyParts3D, © The Database
Center for Life Science licensed under CC Attribution 4.0 International". It comes from its
[download page](https://dbarchive.biosciencedbc.jp/en/bodyparts3d/download.html).

**Cost:** A second set of shapes to download. They are kept outside the repository, like Z-Anatomy.
