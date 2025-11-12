#include <iostream>
#include "utils.hpp"
#include "script_processor.hpp"

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cout << "Usage: " << argv[0] << " <path_to_rxdata> <script_name>" << std::endl;
        return 1;
    }
    
    std::string rxdata_path = argv[1];
    std::string script_name = argv[2];
    
    if (!fileExists(rxdata_path)) {
        std::cout << "File not found: " << rxdata_path << std::endl;
        return 1;
    }
    
    std::cout << "Loading scripts from: " << rxdata_path << std::endl;
    
    try {
        auto scripts = loadScripts(rxdata_path);
        printScriptByName(scripts, script_name);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}