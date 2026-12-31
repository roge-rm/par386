# make -f Makefile -f host/ce/check.mk ce-screen-test
.PHONY: ce-screen-test
ce-screen-test: $(ART)/art.rcp
	mkdir -p build/ce
	for flag in -DSH3 -DARM "-DARM -DWIN32_PLATFORM_PSPC=300"; do \
		$(HOSTCC) -Wno-multichar -Wno-unused-parameter -DPAR_CE $$flag -Ihost/ce -Isrc/ce -Isrc/palm \
			host/ce/screen_test.c src/ce/screen.c src/core/gfx.c src/core/to16.c \
			-o build/ce/screen-test && build/ce/screen-test || exit 1; \
	done

.PHONY: ce-map-test
ce-map-test: build/courses/Par386-Test.pdb
	mkdir -p build/ce
	$(HOSTCC) -DPAR_CE -DSH3 host/rulestest.c $(HOSTSRC) -lm -o build/ce/map-test
	build/ce/map-test --jornada-map $<
