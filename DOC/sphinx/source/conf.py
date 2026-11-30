project = "MABY"
author = "Maximilian Hoffmann"
copyright = "2026, Maximilian Hoffmann"
language = "de"

extensions = [
    "myst_parser",
    "sphinx.ext.todo",
    "sphinxcontrib.inkscapeconverter",
]

source_suffix = {
    ".rst": "restructuredtext",
    ".md": "markdown",
}

myst_enable_extensions = [
    "colon_fence",
    "deflist",
    "dollarmath",
    "amsmath",
]
myst_heading_anchors = 3

todo_include_todos = True

suppress_warnings = ["toc.multiple_toc_parents"]

root_doc = "DOC/sphinx/source/index"

include_patterns = [
    "DOC/sphinx/source/**",
    "REALTIME/**/_build/sphinx/**",
    "LINUX_RT/sphinx/**",
    "LINUX_RT/*/sphinx/**",
]
exclude_patterns = [
    ".git",
    "**/.venv",
    "DOC/sphinx/_build",
    "REALTIME/_BUILD",
    "LINUX_RT/*/build",
    "LINUX_RT/*/poky",
    "LINUX_RT/*/meta-openembedded",
    "LINUX_RT/*/meta-raspberrypi",
]

html_theme = "furo"
html_title = "MABY Dokumentation"
html_static_path = ["_static"]
html_extra_path = ["_html_extra"]

latex_engine = "xelatex"
latex_elements = {
    "sphinxsetup": "iconpackage=none",
}
