SPHINXBUILD = .venv/bin/sphinx-build
SOURCEDIR = ../..
CONFDIR = source
BUILDDIR = _build

PDF_maby_pdf = maby
PDF_mp1_pdf = mp1
PDF_mp2_pdf = mp2
PDF_mp_pdf = mp_cs

.PHONY: help clean Makefile maby_pdf mp1_pdf mp2_pdf mp_pdf

help:
	@$(SPHINXBUILD) -M help $(SOURCEDIR) $(BUILDDIR) -c $(CONFDIR)

clean:
	rm -rf $(BUILDDIR)

maby_pdf mp1_pdf mp2_pdf mp_pdf:
	@$(SPHINXBUILD) -M latex $(SOURCEDIR) $(BUILDDIR) -c $(CONFDIR)
	$(MAKE) -C $(BUILDDIR)/latex $(PDF_$@).pdf
	@echo "PDF: $(BUILDDIR)/latex/$(PDF_$@).pdf"

%: Makefile
	@$(SPHINXBUILD) -M $@ $(SOURCEDIR) $(BUILDDIR) -c $(CONFDIR)
