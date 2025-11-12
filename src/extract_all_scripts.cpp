#include <iostream>
#include "utils.hpp"
#include "script_processor.hpp"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cout << "Usage: " << argv[0] << " <path_to_rxdata>" << std::endl;
        return 1;
    }
    
    std::string rxdata_path = argv[1];
    
    if (!fileExists(rxdata_path)) {
        std::cout << "File not found: " << rxdata_path << std::endl;
        return 1;
    }
    
    try {
        extractAllScripts(rxdata_path);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}