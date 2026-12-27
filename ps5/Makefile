# ZeroDroid PS5 Edition
PS5_PAYLOAD_SDK ?= $(CURDIR)/build/toolchain/ps5-payload-sdk
export PS5_PAYLOAD_SDK
SDK := $(PS5_PAYLOAD_SDK)
CXX := $(SDK)/bin/prospero-clang++
CORE := ../switch/src/core
STREAM := ../switch/src/switch/stream
RTC := build/rtc
MEDIA := build/media
HB := $(SDK)/target/user/homebrew
CPPFLAGS := -DZD_PS5 -DZERODROID_VERSION=\"0.1.0-alpha\" -Isrc -I$(CORE) -I$(STREAM) \
  -I../switch/vendor -I$(MEDIA)/include -I$(RTC)/include -I$(HB)/include -I$(HB)/include/SDL2
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -ffunction-sections -fdata-sections -MMD -MP
VPATH := src:$(CORE):$(STREAM)
OBJS := $(addprefix build/,main.o bsd.o pad.o assets.o boosteroid_api.o http.o qrcodegen.o \
  audio_jitter.o video_jitter.o video_decoder.o websocket.o engine.o)
LDLIBS := -L$(RTC)/lib -lpeer -lsrtp2 -lusrsctp -lmbedtls -lmbedx509 -lmbedcrypto \
  -leverest -lp256m -L$(HB)/lib -lSDL2_image -ljpeg -lwebpdemux -lwebp -lsharpyuv -lSDL2_ttf -lfreetype -lbz2 -lpng16 -lcurl -lpsl -lssl \
  -lcrypto -lzstd $(MEDIA)/lib/libavcodec.a $(MEDIA)/lib/libavutil.a -lz -lopus -lSDL2 -liconv \
  -lSceSystemService -lSceUserService -lScePad -lSceAudioOut -lsamplerate -lSceVideoOut \
  -lSceKeyboard -lSceImeDialog -lkernel
ELF := build/ZeroDroid-PS5.elf
.PHONY: all deps check full-check verify release
all: $(ELF)
deps: $(RTC)/.complete $(MEDIA)/lib/libavcodec.a
$(RTC)/.complete: tools/rtc.sh tools/bsd.h tools/compat/endian.h ../switch/deps/patches/libpeer-switch.patch
	bash tools/rtc.sh
	@touch $@
$(MEDIA)/lib/libavcodec.a: tools/media.sh
	bash tools/media.sh
build/%.o: %.cpp $(RTC)/.complete $(MEDIA)/lib/libavcodec.a Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@
build/assets.o: src/assets.S ../switch/romfs/cacert.pem $(wildcard assets/*.ttf)
	@mkdir -p build
	$(SDK)/bin/prospero-clang -c $< -o $@
$(ELF): $(OBJS) Makefile
	$(CXX) -Wl,--gc-sections,--strip-debug,-Map,build/link.map -o $@ $(OBJS) $(LDLIBS)
release: $(ELF)
	bash tools/release.sh
verify: $(ELF)
	bash tools/verify.sh
full-check:
	bash tests/check.sh --full
check:
	bash tests/check.sh
-include $(OBJS:.o=.d)
