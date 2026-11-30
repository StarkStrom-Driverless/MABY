SPHINXBUILD = .venv/bin/sphinx-build
SOURCEDIR = ../..
CONFDIR = source
BUILDDIR = _build

.PHONY: help clean Makefile

help:
	@$(SPHINXBUILD) -M help $(SOURCEDIR) $(BUILDDIR) -c $(CONFDIR)

clean:
	rm -rf $(BUILDDIR)

%: Makefile
	@$(SPHINXBUILD) -M $@ $(SOURCEDIR) $(BUILDDIR) -c $(CONFDIR)
