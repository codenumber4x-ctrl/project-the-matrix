"""Settings for building the documentation. See planning-tools.md."""

project = "The Matrix"
extensions = ["myst_parser", "sphinx_needs", "sphinxcontrib.mermaid"]
html_theme = "furo"
html_title = "The Matrix manual"

# Allow formulas between $ signs, as GitHub does.
myst_enable_extensions = ["dollarmath"]

# Draw ```mermaid blocks, so the same file works here and on GitHub.
myst_fence_as_directive = ["mermaid"]
myst_heading_anchors = 3

needs_id_regex = r"^(REQ|DES|TST)-[A-Z]+-[0-9]{3}$"
