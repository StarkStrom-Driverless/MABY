# MABY
## Description
The MABY (Micro Auto Box Evolution Y) is a self developed "Vehicle Control Unit" (VCU) used in formula student.

## Overview
- [Software Overview](DOC/Software-Overview.md)
- [Realtime software (structure, build)](REALTIME/README.md)
- [Yocto real-time Linux images for the Raspberry Pi 4 (PREEMPT_RT, Xenomai, standard)](REALTIME/BSP/rpi4/yocto/README.md)

## Documentation
The documentation is in `DOC/sphinx`. Run from `REALTIME/`:

```bash
cmake -S ../DOC/sphinx -B _BUILD/doc
cmake --build _BUILD/doc --target doc_html
cmake --build _BUILD/doc --target doc_mp2
```

| Target | Output |
|---|---|
| `doc_html` | website, `_BUILD/doc/html/index.html` |
| `doc_maby`, `doc_mp1`, `doc_mp2`, `doc_mp` | `_BUILD/doc/pdf/<name>.pdf` |
| `doc` | everything |

The PDFs need `xelatex`, `latexmk` and `inkscape`, the website only needs Python.
