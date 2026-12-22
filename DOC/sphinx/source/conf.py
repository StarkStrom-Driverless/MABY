from furo.navigation import get_navigation_tree

project = "MABY"
author = "Maximilian Hoffmann"
copyright = "2026, Maximilian Hoffmann"
language = "en"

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
html_title = "MABY Documentation"
html_static_path = ["_static"]
html_extra_path = ["_html_extra"]

latex_engine = "xelatex"
latex_additional_files = ["_latex/mabystyle.sty"]
latex_elements = {
    "papersize": "a4paper",
    "pointsize": "10pt",
    "extraclassoptions": "oneside,openany",
    "passoptionstopackages": r"\PassOptionsToPackage{numfigreset=1}{sphinx}",
    "fncychap": "",
    "makeindex": "",
    "printindex": "",
    "figure_align": "!htbp",
    "fontpkg": r"""
\setmainfont{FiraSans}[
  Extension      = .otf,
  UprightFont    = *-Book,
  ItalicFont     = *-BookItalic,
  BoldFont       = *-SemiBold,
  BoldItalicFont = *-SemiBoldItalic
]
\setsansfont{FiraSans}[
  Extension      = .otf,
  UprightFont    = *-Book,
  ItalicFont     = *-BookItalic,
  BoldFont       = *-SemiBold,
  BoldItalicFont = *-SemiBoldItalic
]
\setmonofont{FiraMono}[
  Scale          = 0.88,
  Extension      = .otf,
  UprightFont    = *-Regular,
  ItalicFont     = *-Oblique,
  BoldFont       = *-Medium,
  BoldItalicFont = *-MediumOblique
]
""",
    "sphinxsetup": ",".join([
        "iconpackage=none",
        "hmargin=2.2cm",
        "vmargin={2.3cm,2.1cm}",
        "TitleColor={HTML}{1F3A5F}",
        "InnerLinkColor={HTML}{1F3A5F}",
        "OuterLinkColor={HTML}{3B6BA5}",
        "TableRowColorHeader={HTML}{DAE8FC}",
        "TableRowColorOdd={HTML}{FFFFFF}",
        "TableRowColorEven={HTML}{F5F7FA}",
        "VerbatimColor={HTML}{F5F7FA}",
        "VerbatimBorderColor={HTML}{D5DCE6}",
        "verbatimvisiblespace={}",
        "pre_border-width=0.4pt",
        "pre_border-radius=2pt",
        "pre_padding=5pt",
    ]),
    "preamble": r"\usepackage{mabystyle}",
}
latex_documents = [
    ("DOC/sphinx/source/maby/index", "maby.tex", "MABY System Documentation", author, "manual"),
    ("DOC/sphinx/source/mp1/index", "mp1.tex", "Master Project 1", author, "manual"),
    ("DOC/sphinx/source/mp2/index", "mp2.tex", "Master Project 2", author, "manual"),
    ("DOC/sphinx/source/mp/index", "mp.tex", "Master Project (Computer Science)", author, "manual"),
]


def _top_level_navigation(app, pagename, templatename, context, doctree):
    if "toctree" in context:
        context["furo_navigation_tree"] = get_navigation_tree(
            context["toctree"](
                collapse=True,
                titles_only=True,
                maxdepth=1,
                includehidden=True,
            )
        )


def setup(app):
    app.connect("html-page-context", _top_level_navigation, priority=600)
