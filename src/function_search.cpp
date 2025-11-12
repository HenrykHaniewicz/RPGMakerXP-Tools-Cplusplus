#include <iostream>
#include "utils.hpp"
#include "script_processor.hpp"

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cout << "Usage: " << argv[0] << " <path_to_rxdata> <function_name>" << std::endl;
        return 1;
    }
    
    std::string rxdata_path = argv[1];
    std::string function_name = argv[2];
    
    if (!fileExists(rxdata_path)) {
        std::cout << "File not found: " << rxdata_path << std::endl;
        return 1;
    }
    
    std::cout << "Loading scripts from: " << rxdata_path << std::endl;
    
    try {
        auto scripts = loadScripts(rxdata_path);
        
        std::cout << "Searching for function: '" << function_name << "'..." << std::endl;
        auto results = searchFunction(scripts, function_name);
        
        if (!results.empty()) {
            std::cout << "\nFunction '" << function_name << "' found in:" << std::endl;
            for (const auto& name : results) {
                std::cout << " - " << name << std::endl;
            }
        } else {
            std::cout << "\nFunction '" << function_name << "' not found in any script." << std::endl;
            
            auto all_funcs = listAllFunctions(scripts);
            std::cout << "\nHere is a list of all " << all_funcs.size() 
                     << " functions found in the script database:\n" << std::endl;
            
            for (const auto& func : all_funcs) {
                std::cout << " - " << func << std::endl;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}