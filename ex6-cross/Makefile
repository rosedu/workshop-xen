CFLAGS  = -Wall -g
# a-side programs run in Dom0 (dynamic); b-side programs run inside box1,
# which has no Xen libraries, so they are linked statically.
LDLIBS  = -lxenevtchn -lxengnttab -lxentoollog -lxentoolcore

all: evt-a gnt-a evt-b gnt-b

evt-b gnt-b: LDFLAGS += -static

clean:
	rm -f evt-a gnt-a evt-b gnt-b

.PHONY: all clean
