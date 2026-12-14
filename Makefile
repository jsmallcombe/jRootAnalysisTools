#
#
#	 Root Analysis Tools Library
#	17 Nov 2019
#	.smallcombe@outlook.com
#
#

ROOT_LIBS = $(shell root-config --glibs)
ROOT_GCC_FLAGS = $(shell root-config --cflags)
ROOT_LIBSEXTRA = -lSpectrum -lMinuit -lTreeViewer -lROOTTreeViewer
### library will compile an work 99.9% without TreeViewer ROOTTreeViewer
# -lX11

J_LIB = $(shell pwd)
J_INCLUDE = $(shell pwd)/include

CC = $(shell root-config --cxx)
CFLAGS = $(ROOT_GCC_FLAGS) -g -fPIC -Wall
ROOTCLING = $(shell root-config --bindir)/rootcling
#-Xlinker --verbose -std=c++0x -I$(LIB)/include


HEAD = $(wildcard include/j_*.h)
OBJECTS = $(patsubst include/%.h,bin/build/%.o,$(HEAD))

TARG = bin/libJanalysistools.so
	
# OBJECTS+= bin/build/yield.o
# OBJECTSEX+= bin/build/yield.o

main: $(TARG) bin/BuildInfo docs/html

date:
	bash bin/build/date.sh $(HEAD)

bin/BuildInfo:
	bash bin/build/buildinfo.sh
	
$(TARG): $(OBJECTS) bin/DictOutput.cxx
	$(CC) $(CFLAGS) -o $@ -shared bin/DictOutput.cxx $(OBJECTS) -I. -I$(J_INCLUDE) $(ROOT_LIBS) $(ROOT_LIBSEXTRA)
	bash bin/build/header.sh
	bash bin/build/make_export.sh

bin/build/Linkdef.h: $(HEAD)
	bash bin/build/link.sh $(HEAD)

bin/DictOutput.cxx: $(HEAD) bin/build/Linkdef.h
	$(ROOTCLING) -f $@ -I$(J_INCLUDE) $(HEAD) bin/build/Linkdef.h

bin/build/%.o: src/%.cpp include/%.h
	$(CC) $(CFLAGS) -o $@ -c $< -I$(J_INCLUDE)

bin/build/%.o: src/*/%.cpp include/%.h
	$(CC) $(CFLAGS) -o $@ -c $< -I$(J_INCLUDE)
	
docs/html :
	@command -v doxygen >/dev/null 2>&1 && doxygen docs/Doxyfile || true

clean:
	rm -f $(J_LIB)/bin/build/*.o
	rm -f $(J_LIB)/bin/build/Linkdef.h
	rm -f $(J_LIB)/bin/*.*
	rm -f $(J_LIB)/bin/BuildInfo
	rm -f $(J_LIB)/include/jlibmaster.h
	rm -rf $(J_LIB)/docs/html $(J_LIB)/docs/index.html
	rm -f $(MINI)
	rm -f $(TARG)
	rm -f $(TARGB)
