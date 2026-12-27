from docutils import nodes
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

root_doc = "index"

single_page_docs = ["mp1/index", "mp2/index"]
exclude_patterns = [
    "mp1/[!i]*.md",
    "mp1/*/*.md",
    "mp2/[!i]*.md",
]

html_theme = "furo"
html_title = "MABY Documentation"
html_static_path = ["_static"]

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
    ("maby/index", "maby.tex", "MABY System Documentation", author, "manual"),
    ("mp1/index", "mp1.tex", "Master Project 1", author, "manual"),
    ("mp2/index", "mp2.tex", "Master Project 2", author, "manual"),
    ("mp/index", "mp.tex", "Master Project (Computer Science)", author, "manual"),
]


def _navigation(app, pagename, templatename, context, doctree):
    if "toctree" in context:
        single_page = pagename in single_page_docs
        context["furo_navigation_tree"] = get_navigation_tree(
            context["toctree"](
                collapse=True,
                titles_only=not single_page,
                maxdepth=2 if single_page else 1,
                includehidden=True,
            )
        )


def _number_sections(items, prefix, numbers):
    for index, item in enumerate(items, start=1):
        number = (*prefix, index)
        for child in item.children:
            if isinstance(child, nodes.bullet_list):
                _number_sections(child.children, number, numbers)
            else:
                for reference in child.findall(nodes.reference):
                    reference["secnumber"] = number
                    numbers[reference["anchorname"]] = number


def _number_single_pages(app, env):
    for docname in single_page_docs:
        numbers = {}
        for page in env.tocs[docname].children:
            for child in page.children:
                if isinstance(child, nodes.bullet_list):
                    _number_sections(child.children, (), numbers)
        env.toc_secnumbers[docname] = numbers
    return []


def setup(app):
    app.connect("env-get-updated", _number_single_pages, priority=600)
    app.connect("html-page-context", _navigation, priority=600)
