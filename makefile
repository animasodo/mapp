BUILD_DIR		= build
LIBRARIES_DIR	= libraries

MAPP          	= $(BUILD_DIR)/mapp
PACK_ASSETS     = $(BUILD_DIR)/pack-assets
MANIFEST_GEN    = $(BUILD_DIR)/manifest-gen
BYTECODE_COMP	= $(BUILD_DIR)/bytecode-comp
SPRITE_CONVERTER= $(BUILD_DIR)/sprite-converter
CHARSET_CONVERTER= $(BUILD_DIR)/charset-converter

CXX      = g++
CXXFLAGS = -Wall -Wextra -std=c++20 -I $(LIBRARIES_DIR)

all: $(BUILD_DIR) $(MAPP) $(DISK_LISTER) $(PACK_ASSETS) $(MANIFEST_GEN) $(BYTECODE_COMP) $(SPRITE_CONVERTER) $(CHARSET_CONVERTER)

avail: all
	@mkdir -p ~/.local/bin
	@cp $(BUILD_DIR)/* ~/.local/bin/

$(BUILD_DIR):
	mkdir $(BUILD_DIR)

$(MAPP): mapp.cpp
	$(CXX) $(CXXFLAGS) -o $(MAPP) $^

$(PACK_ASSETS): pack-assets.cpp disk.cpp
	$(CXX) $(CXXFLAGS) -o $(PACK_ASSETS) $^

$(MANIFEST_GEN): manifest-gen.cpp
	$(CXX) $(CXXFLAGS) -o $(MANIFEST_GEN) $^

$(BYTECODE_COMP): bytecode-comp.cpp
	$(CXX) $(CXXFLAGS) -o $(BYTECODE_COMP) $^

$(SPRITE_CONVERTER): sprite-converter.cpp
	$(CXX) $(CXXFLAGS) -o $(SPRITE_CONVERTER) $^
	
$(CHARSET_CONVERTER): charset-converter.cpp
	$(CXX) $(CXXFLAGS) -Dcimg_display=0 -o $(CHARSET_CONVERTER) $^

clean:
	rm -rf $(BUILD_DIR)
