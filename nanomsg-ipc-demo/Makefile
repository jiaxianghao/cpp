NANOMSG_ROOT ?= /data/work/uos_3rdparty_mh/nanomsg
PROTOBUF_ROOT ?= /data/work/uos_3rdparty_mh/protobuf-3.8.0/16.04
CPPFLAGS += -I$(NANOMSG_ROOT)/include -I$(PROTOBUF_ROOT)/include
CXXFLAGS += -std=c++11 -Wall -Wextra -g
LDFLAGS += -L$(NANOMSG_ROOT)/lib -Wl,-rpath,$(NANOMSG_ROOT)/lib
LDFLAGS += -L$(PROTOBUF_ROOT)/lib -Wl,-rpath,$(PROTOBUF_ROOT)/lib
LDLIBS += -lnanomsg -lprotobuf -pthread

.PHONY: all
all: server client

%.pb.cc %.pb.h: %.proto
	LD_LIBRARY_PATH=$(PROTOBUF_ROOT)/lib $(PROTOBUF_ROOT)/lib/protoc --cpp_out=. $<

demo_wan.pb.o: demo_wan.pb.cc demo_wan.pb.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

server client: %: %.cc demo.h demo_wan.pb.h demo_wan.pb.o
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< demo_wan.pb.o $(LDFLAGS) $(LDLIBS) -o $@
