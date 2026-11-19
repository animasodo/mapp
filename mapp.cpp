#include <filesystem>
#include <iostream>
#include <string>
#include <fstream>
#include "json.hpp" // nlohmann/json

using namespace std;
using json = nlohmann::json;

unsigned char currentChar, oldChar, buffer[65536];
unsigned int counter = 0, outSize = 0, compressedLength = 0, finSize;
int width = 0, height = 0;
bool use_list = false;
vector<uint8_t> script_data;
vector<string> script_names;
string filenameOutput;

const string HELP = "Usage:\n        mapp [infile] [options]\n"
                    "Options:\n"
                    "    -h  prints this message.\n"
                    "    -o  outputs with custom filename.\n"
                    "    -j  imports an entity json file.\n"
                    "    -s  imports a compiled script file.\n"
                    "    -n  imports a listing of compiled script names\n";

// enums
enum entity_type {
    STATIC,
    RANDOM_MOVE,
    FOLLOW_PLAYER
};

std::map<std::string, entity_type> string_to_enum_type = {
    { "static", STATIC },
    { "random", RANDOM_MOVE },
    { "follow", FOLLOW_PLAYER }
};
                    
// structs
typedef struct{
    uint8_t x, y;
    string script;
} warp;

typedef struct{
    uint8_t x, y;
    entity_type type;
} entity;

// vectors
vector<warp> warps;
vector<entity> entities;

void from_json(const json& j, warp& w) {
    try {
        j.at("x").get_to(w.x);
        j.at("y").get_to(w.y);
        j.at("script").get_to(w.script);
    }catch (nlohmann::detail::out_of_range &e) {
        cout << "Warning: One or more values in a warp are missing." << endl;
    }catch (nlohmann::detail::type_error &e) {
        cout << "Warning: One or more values in a warp are the wrong type." << endl;
    }
}

void from_json(const json& j, entity& e) {
    string type;
    try {
        j.at("x").get_to(e.x);
        j.at("y").get_to(e.y);
        j.at("type").get_to(type);
        e.type = string_to_enum_type.at(type);
    }catch (nlohmann::detail::out_of_range &e) {
        cout << "Warning: One or more values in an entity are missing." << endl;
    }catch (nlohmann::detail::type_error &e) {
        cout << "Warning: One or more values in an entity are the wrong type." << endl;
    }catch (std::out_of_range &e){
        cout << "Warning: An entity type is incorrect." << endl;
    }
}

unsigned int find_script(string name){
    for(unsigned int i = 0; i < script_names.size(); i++){
        if(script_names[i] == name) return i;
    }
    cerr << "Error: A script name could not be found." << endl;
    exit(1);
}

int main(int argc, char *argv[]) {
    if (argc == 1) {
        cerr << "Error: Arguments not provided." << endl;
        return 1;
    }

    ifstream file_in(argv[1], ios::binary);
    if (!file_in.is_open()) {
        cerr << "Error: Can't open map file." << endl;
        return 1;
    }

    filesystem::path filenameIn(argv[1]);
    filenameOutput = filenameIn.replace_extension("out").string();

    for (int a = 1; a < argc; a++) {
        string argument = argv[a];
        if (argument == "-h") {
            cout << HELP;
            return 1;
        }
        if (argument == "-o") {
            filenameOutput = argv[++a];
        }
        if (argument == "-j") {
            ifstream jsonFile(argv[++a]);
            if (!jsonFile.is_open()) {
                cerr << "Error: Can't open json file." << endl;
                return 1;
            }
            json jsonData = json::parse(jsonFile);

            try {
                width = jsonData.at("width");
                height = jsonData.at("height");
            }catch (nlohmann::detail::out_of_range &e) {
                cout << "Warning: Cannot find width or height in json." << endl;
            }catch (nlohmann::detail::type_error &e) {
                cout << "Warning: Width and height values are the wrong format." << endl;
            }

            if (jsonData.contains("warps")) {
                warps = jsonData["warps"].get<vector<warp>>();
            }
            if (jsonData.contains("entities")) {
                entities = jsonData["entities"].get<vector<entity>>();
            }
            jsonFile.close();
        }
        if (argument == "-s") {
            ifstream compiled_scripts(argv[++a], ios::binary);
            if (!compiled_scripts.is_open()) {
                cerr << "Error: Can't open compiled script file." << endl;
                return 1;
            }
            script_data = vector<uint8_t>(istreambuf_iterator<char>(compiled_scripts), {});
            compiled_scripts.close();
        }
        if (argument == "-n") {
            ifstream script_name_file(argv[++a], ios::binary);
            if (!script_name_file.is_open()) {
                cerr << "Error: Can't open script name list file." << endl;
                return 1;
            }
            
            string line;
            while(getline(script_name_file, line)){
                script_names.push_back(line);
            }

            script_name_file.close();
        }
    }

    if (width == 0 || height == 0) {
        cerr << "Error: Width and height must be set." << endl;
        return 1;
    }

    ofstream file_out(filenameOutput, ios::binary);

    finSize = filesystem::file_size(argv[1]);

    int currentByte = file_in.get();
    if (currentByte == EOF) {
        cerr << "Error: Input file is empty." << endl;
        return 1;
    }

    oldChar = static_cast<unsigned char>(currentByte);
    counter = 1;

    // header
    buffer[outSize++] = 0x4d; // M
    buffer[outSize++] = 0x50; // P
    // size
    buffer[outSize++] = static_cast<uint8_t>(width);
    buffer[outSize++] = static_cast<uint8_t>(height);
    // length, left blank until counted
    buffer[outSize++] = 0;
    buffer[outSize++] = 0;

    auto writeRun = [&](unsigned int runLength, unsigned char value) {
        if (runLength <= 7) {
            buffer[outSize++] = static_cast<uint8_t>(((runLength - 1) << 5) | (value & 0x1F));
            compressedLength++;
        } else {
            buffer[outSize++] = static_cast<uint8_t>(0xE0 | (value & 0x1F));
            buffer[outSize++] = static_cast<uint8_t>(runLength);
            compressedLength += 2;
        }
    };

    // map data
    while ((currentByte = file_in.get()) != EOF) {
        currentChar = static_cast<uint8_t>(currentByte);

        if (currentChar == oldChar && counter < 255) {
            counter++;
        } else {
            writeRun(counter, oldChar);
            counter = 1;
            oldChar = currentChar;
        }
    }

    writeRun(counter, oldChar);

    // compressed map length (little endian)
    buffer[4] = static_cast<uint8_t>(static_cast<uint16_t>(compressedLength) & 0x00FF);
    buffer[5] = static_cast<uint8_t>((static_cast<uint16_t>(compressedLength) & 0xFF00) >> 8);

    // warps
    for (warp w : warps) {
        buffer[outSize++] = 0x57; // W
        buffer[outSize++] = w.x;
        buffer[outSize++] = w.y;
        buffer[outSize++] = static_cast<uint8_t>(find_script(w.script));
    }

    for (entity e : entities) {
        buffer[outSize++] = 0x45; // E
        buffer[outSize++] = e.x;
        buffer[outSize++] = e.y;
        buffer[outSize++] = e.type;
    }

    // script
    buffer[outSize++] = 0x53; // S
    for (uint8_t b : script_data) {
        buffer[outSize++] = b;
    }

    file_out.write(reinterpret_cast<const ostream::char_type *>(buffer), outSize);
    
    file_in.close();
    file_out.close();
    return 0;
}
