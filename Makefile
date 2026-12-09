CC      := clang
ARCH    := -arch x86_64
CFLAGS  := $(ARCH) -O2 -Wall -Wextra
ENETDIR := third_party/enet-1.2.5
BUILDDIR := build

ENET_SRCS := callbacks.c host.c list.c packet.c peer.c protocol.c unix.c
ENET_OBJS := $(patsubst %.c,$(BUILDDIR)/enet_%.o,$(ENET_SRCS))
ENET_CFLAGS := $(ARCH) -O2 -I$(ENETDIR)/include \
               -DHAS_FCNTL=1 -DHAS_POLL=1 -DHAS_INET_PTON=1 \
               -DHAS_INET_NTOP=1 -DHAS_MSGHDR_FLAGS=1 -DHAS_SOCKLEN_T=1

TARGET := civ6-eos-bridge

.PHONY: all clean

all: $(TARGET)

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

$(BUILDDIR)/enet_%.o: $(ENETDIR)/%.c | $(BUILDDIR)
	$(CC) $(ENET_CFLAGS) -c $< -o $@

$(BUILDDIR)/libenet_fxs.a: $(ENET_OBJS)
	ar rcs $@ $^

$(TARGET): src/civ6_eos_bridge.c $(BUILDDIR)/libenet_fxs.a
	$(CC) $(CFLAGS) -I$(ENETDIR)/include src/civ6_eos_bridge.c $(BUILDDIR)/libenet_fxs.a \
		-framework CoreFoundation -ldl -o $@

clean:
	rm -rf $(BUILDDIR) $(TARGET)
