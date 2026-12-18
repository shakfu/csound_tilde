SCRIPTS := source/scripts
CONFIG := Release
CSOUND7 := vendor/CsoundLib64.framework

.PHONY: all build test vendor clean clean-build clean-externals reset setup

all: build

$(CSOUND7):
	@python3 $(SCRIPTS)/vendor_csound7.py

vendor: $(CSOUND7)

build: clean-externals $(CSOUND7)
	@mkdir -p build && cd build && cmake -GXcode .. && \
		cmake --build . --config $(CONFIG)

test: $(CSOUND7)
	@mkdir -p build && cd build && cmake -GXcode .. > /dev/null && \
		cmake --build . --config $(CONFIG) --target csound_tilde_tests csound7_tests csnd_code_tests > /dev/null && \
		ctest -C $(CONFIG) --output-on-failure

clean: clean-build

clean-build:
	@rm -rf build

clean-externals:
	@rm -rf externals

reset: clean-externals clean-build

setup:
	git submodule init
	git submodule update
	ln -s $(shell pwd) "$(HOME)/Documents/Max 9/Packages/$(shell basename `pwd`)"
