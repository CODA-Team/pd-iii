CXX ?= c++
CPPFLAGS = -Icompat
CXXFLAGS = -O3 -DNDEBUG -std=c++14 -Wall
LDFLAGS =

PDREV_SRC := \
	pdrev_author/main.cpp \
	pdrev_author/mymeasure.cpp \
	pdrev_author/argument.cpp \
	pdrev_author/mystring.cpp \
	pdrev_author/graph.cpp

MSPD_SRC := \
	mspd_mss_terminal/main.cpp \
	mspd_mss_terminal/mymeasure.cpp \
	mspd_mss_terminal/argument.cpp \
	mspd_mss_terminal/mystring.cpp \
	mspd_mss_terminal/graph.cpp

.PHONY: all clean

all: bin/pd_rev_author_st bin/mspd_mss_terminal_author_st

bin/pd_rev_author_st: $(PDREV_SRC)
	@mkdir -p bin
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(PDREV_SRC) $(LDFLAGS) -o $@

bin/mspd_mss_terminal_author_st: $(MSPD_SRC)
	@mkdir -p bin
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(MSPD_SRC) $(LDFLAGS) -o $@

clean:
	rm -rf bin
