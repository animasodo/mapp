//
// charset-converter
// converts a charset image into a binary
//

#include <filesystem>
#include <iostream>
#include <string>
#include <fstream>
#include <cinttypes>
#include <vector>
#include <format>
#include "CImg.h"

#define TILE_SIZE 8

using std::cout;
using std::cerr;
using std::endl;

bool padding = false;

uint8_t pack_into_uint(std::vector<bool> booleans){
    int idx = booleans.size() - 1;
    uint8_t final = 0;

    for(auto a : booleans) final |= (a << idx--);

    return final;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        cout << "Usage:\n        " << argv[0] << " [in] [options]" << endl;
        cout << "Options:" << endl;
        cout << "    -o  defines the file output." << endl;
        return 1;
    }
    std::string in_path = argv[1], out_path = std::filesystem::path(in_path).replace_extension("out").string();
    for(int i = 2; i < argc; i++){
        std::string argument = argv[i];
        if(argument == "-o"){
            out_path = argv[++i];
        }
    }

    std::ifstream file_in(in_path);
    if (!file_in.is_open()) {
        cerr << "Error: Can't open input file." << endl;
        return 1;
    }

    cimg_library::CImg<bool> image(in_path.c_str());

    if(image.width() % 8 || image.height() % 8){
        cerr << "Warning: This image is not divisable by 8." << endl;
    }

    const auto pixel_length = image.width() * image.height();

    std::vector<uint8_t> binary_data;

    int i = 0, l = 0;
    while(i < pixel_length){
        for(size_t j = 0; j < TILE_SIZE; j++){
            std::vector<bool> booleans;
            for(size_t k = 0; k < TILE_SIZE; k++){
                booleans.push_back(image[i + (j * image.width()) + k]);
            }
            binary_data.push_back(pack_into_uint(booleans));
        }

        if(((i + TILE_SIZE) - (l * TILE_SIZE) * image.width()) < image.width()) i += TILE_SIZE;
        else i = (++l * image.width()) * TILE_SIZE;
    }

    std::ofstream file_out(out_path, std::ios_base::binary);

    for(auto d : binary_data){
        file_out.put(static_cast<uint8_t>(d));
    }
    
    file_in.close();
    file_out.close();
    return 0;
}
