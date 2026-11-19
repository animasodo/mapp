//
// sprite-converter
// converts sritemate (.spm) files into binaries for c64
//

#include <filesystem>
#include <iostream>
#include <string>
#include <fstream>
#include <cinttypes>
#include "json.hpp" // nlohmann/json

using std::cout;
using std::cerr;
using std::endl;
using json = nlohmann::json;

bool padding = false;

typedef struct{
    bool multicolor;
    std::vector<std::vector<int>> pixels;
} sprite;

uint32_t pack_into_boolean(std::vector<bool> booleans){
    int idx = booleans.size() - 1;
    uint32_t final = 0;

    for(auto a : booleans) final |= (a << idx--);

    return final;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        cout << "Usage:\n        " << argv[0] << " [in] [options]" << endl;
        cout << "Options:" << endl;
        cout << "    -o  defines the file output." << endl;
        cout << "    -p  add a final byte as padding." << endl;
        return 1;
    }
    std::string in_path = argv[1], out_path = std::filesystem::path(in_path).replace_extension("out").string();
    for(int i = 2; i < argc; i++){
        std::string argument = argv[i];
        if(argument == "-o"){
            out_path = argv[++i];
        }
        if(argument == "-p"){
            padding = true;
        }
    }

    std::ifstream file_in(in_path);
    if (!file_in.is_open()) {
        cerr << "Error: Can't open input file." << endl;
        return 1;
    }

    nlohmann::json j = nlohmann::json::parse(file_in); // a spritemate file is literally just a json
    std::vector<sprite> sprites;
    std::vector<uint8_t> binary_data;

    try {
        for (const auto& a : j.at("sprites")) {
            sprites.push_back({
                a.at("multicolor").get<bool>(),
                a.at("pixels").get<std::vector<std::vector<int>>>()
            });
        }
    }catch (nlohmann::detail::out_of_range &e) {
        cout << "Warning: One or more values are missing." << endl;
    }catch (nlohmann::detail::type_error &e) {
        cout << "Warning: One or more values are the wrong type." << endl;
    }

    for(auto sprite : sprites){
        for(auto row : sprite.pixels){
            std::vector<bool> bool_row;
            uint32_t packed_int;
            if(sprite.multicolor){
                for(size_t i = 0; i < row.size(); i += 2){
                    switch(row[i]){
                        case 0:
                            bool_row.push_back(0);
                            bool_row.push_back(0);
                            break;
                        case 1:
                            bool_row.push_back(1);
                            bool_row.push_back(0);
                            break;
                        case 2:
                            bool_row.push_back(0);
                            bool_row.push_back(1);
                            break;
                        case 3:
                            bool_row.push_back(1);
                            bool_row.push_back(1);
                            break;
                    }
                }
                packed_int = pack_into_boolean(bool_row);
            }else{
                for(auto r : row) bool_row.push_back(r);
                packed_int = pack_into_boolean(bool_row);
            }
            binary_data.push_back((packed_int >> 16) & 0xFF);
            binary_data.push_back((packed_int >> 8) & 0xFF);
            binary_data.push_back(packed_int & 0xFF);
        }
        if(padding) binary_data.push_back(0);
    }
    
    std::ofstream file_out(out_path, std::ios_base::binary);

    for(auto d : binary_data){
        file_out.put(static_cast<uint8_t>(d));
    }

    file_out.close();
    
    file_in.close();
    file_out.close();
    return 0;
}
