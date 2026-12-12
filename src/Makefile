##
#	debian 12 i386
#
#	cd l4d2_defibfix/src
#	make
##

HX_SDK       = ../hl2sdk-l4d2
HX_METAMOD   = ../mmsource-1.12
HX_SOURCEMOD = ../sourcemod-1.12

##
#	Game L4D2
#	defibfix.ext.so
##

CC       = clang
CXX      = clang++
HX_BUILD = build_l4d2
export LC_ALL = C

HX_INCLUDE = -I. \
  -I$(HX_SDK)/public \
  -I$(HX_SDK)/public/tier0 \
  -I$(HX_SDK)/public/tier1 \
  -I$(HX_SDK)/public/engine \
  -I$(HX_SDK)/public/mathlib \
  -I$(HX_SDK)/public/vstdlib \
  -I$(HX_SDK)/public/game/server \
  -I$(HX_SDK)/public/appframework \
  -I$(HX_METAMOD)/core \
  -I$(HX_METAMOD)/core/sourcehook \
  -I$(HX_SOURCEMOD)/public \
  -I$(HX_SOURCEMOD)/public/jit \
  -I$(HX_SOURCEMOD)/public/amtl \
  -I$(HX_SOURCEMOD)/public/jit/x86 \
  -I$(HX_SOURCEMOD)/public/amtl/amtl \
  -I$(HX_SOURCEMOD)/sourcepawn/include

HX_COMMON_FLAGS = -m32 \
  -march=core2 \
  -mfpmath=sse \
  -pipe \
  -O3 \
  -fPIC \
  -fvisibility=hidden \
  -fno-omit-frame-pointer \
  -fno-strict-aliasing \
  -fno-strict-overflow \
  -DNDEBUG \
  -D_FILE_OFFSET_BITS=64 \
  -mstackrealign

#
HX_FLAGS = -std=c++17 \
  $(HX_COMMON_FLAGS) \
  -fvisibility-inlines-hidden \
  -fno-threadsafe-statics \
  -Wall \
  -Werror \
  -Wno-uninitialized \
  -Wno-sign-compare \
  -Wno-unused \
  -Wno-switch \
  -Wno-unknown-pragmas \
  -Wno-dangling-else \
  -Wno-implicit-int-float-conversion \
  -Wno-tautological-overlap-compare \
  -Wno-ordered-compare-function-pointers \
  -Wno-non-virtual-dtor \
  -Wno-delete-non-virtual-dtor \
  -Wno-overloaded-virtual \
  -Wno-inconsistent-missing-override \
  -Wno-register \
  -Wno-implicit-exception-spec-mismatch \
  -Wno-expansion-to-defined \
  -D_LINUX \
  -DLINUX \
  -DPOSIX \
  -DGNUC \
  -DCOMPILER_GCC \
  -DHAVE_STDINT_H \
  -D_vsnprintf=vsnprintf \
  -DGAME_DLL \
  -DRAD_TELEMETRY_DISABLED \
  -DNO_HOOK_MALLOC \
  -DNO_MALLOC_OVERRIDE

#
HX_FLAGS += -DSE_NUCLEARDAWN=14 -DSE_BLOODYGOODTIME=4 -DSE_LEFT4DEAD=13 \
  -DSE_DEADLOCK=27 -DSE_DARKMESSIAH=2 -DSE_DODS=8 -DSE_ALIENSWARM=17 \
  -DSE_BMS=11 -DSE_TF2=12 -DSE_BLADE=19 -DSE_CS2=25 -DSE_CONTAGION=15 \
  -DSE_MCV=22 -DSE_EPISODEONE=1 -DSE_CSS=6 -DSE_CSGO=23 -DSE_ORANGEBOX=3 \
  -DSE_DOTA=24 -DSE_DOI=21 -DSE_PORTAL2=18 -DSE_LEFT4DEAD2=16 \
  -DSE_INSURGENCY=20 -DSE_EYE=5 -DSE_SDK2013=9 -DSE_HL2DM=7 \
  -DSE_PVKII=10 -DSE_MOCK=26 -DSOURCE_ENGINE=16

#
HX_CFLAGS_CC = $(HX_COMMON_FLAGS)

#
HX_LIB = $(HX_BUILD)/smsdk_ext.o \
  $(HX_BUILD)/detours.o \
  $(HX_BUILD)/defibfix.o \
  $(HX_BUILD)/asm.o \
  $(HX_SDK)/lib/linux/tier1_i486.a \
  $(HX_SDK)/lib/linux/mathlib_i486.a \
  libvstdlib_srv.so \
  libtier0_srv.so

#
.PHONY: all debug

#
all:
	rm -rf $(HX_BUILD)
	mkdir -p $(HX_BUILD)
	rm -f defibfix.ext.so l4d2_defibfix.tar.gz

	ln -sf $(HX_SOURCEMOD)/public/smsdk_ext.cpp
	cp -f $(HX_SDK)/lib/linux/libvstdlib_srv.so libvstdlib_srv.so
	cp -f $(HX_SDK)/lib/linux/libtier0_srv.so libtier0_srv.so

	$(CXX) $(HX_INCLUDE) $(HX_FLAGS) -o $(HX_BUILD)/smsdk_ext.o -c smsdk_ext.cpp
	$(CXX) $(HX_INCLUDE) $(HX_FLAGS) -o $(HX_BUILD)/detours.o -c CDetour/detours.cpp
	$(CXX) $(HX_INCLUDE) $(HX_FLAGS) -o $(HX_BUILD)/defibfix.o -c defibfix.cpp
	$(CC) $(HX_INCLUDE) $(HX_CFLAGS_CC) -o $(HX_BUILD)/asm.o -c asm/asm.c

	$(CXX) -m32 -shared -static-libgcc -static-libstdc++ -Wl,--exclude-libs=libstdc++.a $(HX_LIB) -Wl,-Map=defibfix.map -ldl -lm -o defibfix.ext.so

	strip --strip-debug defibfix.ext.so

	tar -czvf l4d2_defibfix.tar.gz defibfix.ext.so defibfix.txt defibfix.autoload

# make debug
debug:
	-@echo "1. ELF"
	-file defibfix.ext.so

	-@echo "2. NEEDED + RPATH"
	-readelf -d defibfix.ext.so | grep NEEDED
	-readelf -d defibfix.ext.so | grep -qE 'RPATH|RUNPATH' || echo "  (no RPATH/RUNPATH OK)"

	-@echo "3. Exports"
	-nm -D --defined-only --demangle defibfix.ext.so

	-@echo "4. C++ runtime leak check"
	-nm -D --defined-only defibfix.ext.so | grep -E '__cxa_[^f]|_Unwind_|__gxx_|_ZTI|_ZTV' \
	  && echo "  LEAK!" || echo "  OK: C++ runtime hidden"

	-@echo "5. Undefined"
	-nm -D --undefined-only --demangle defibfix.ext.so | sort

	-@echo "6. GLIBC"
	-objdump -T defibfix.ext.so | grep -oE 'GLIBC(XX)?_[0-9.]+' | sort -uV

	-@echo "7. Size"
	-size -A defibfix.ext.so | grep -E '\.(text|rodata|data|bss|eh_frame)'
	-du -h defibfix.ext.so

	-@echo "Load (ldd -r)"
	-LD_LIBRARY_PATH=. ldd -r defibfix.ext.so
