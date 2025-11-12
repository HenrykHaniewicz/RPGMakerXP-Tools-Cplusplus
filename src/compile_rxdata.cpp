#include <iostream>
#include <algorithm>
#include <fstream>
#include "utils.hpp"
#include "script_processor.hpp"

void printSummary(const CompileStats& stats, const std::string& output_path) {
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "Summary:" << std::endl;
    std::cout << "  Updated: " << stats.updated << std::endl;
    std::cout << "  Unchanged: " << stats.skipped << std::endl;
    std::cout << "  Not found: " << stats.not_found << std::endl;
    std::cout << "  Errors: " << stats.error << std::endl;
    
    if (!output_path.empty()) {
        std::cout << "\nUpdated rxdata file written to: " << output_path << std::endl;
    } else {
        std::cout << "\nNo changes made - output file not created" << std::endl;
    }
    
    std::cout << std::string(60, '=') << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "Usage: " << argv[0] << " <rxdata_file> <script_file> [<script_file2> ...]" << std::endl;
        std::cout << "\nExamples:" << std::endl;
        std::cout << "  " << argv[0] << " data/Scripts.rxdata saved/Main.rb" << std::endl;
        std::cout << "  " << argv[0] << " data/Scripts.rxdata saved/Main.rb saved/UI_Bag.rb" << std::endl;
        std::cout << "  " << argv[0] << " data/Scripts.rxdata saved/*.rb" << std::endl;
        return 1;
    }
    
    std::string rxdata_path = argv[1];
    std::vector<std::string> script_patterns;
    
    for (int i = 2; i < argc; i++) {
        script_patterns.push_back(argv[i]);
    }
    
    if (!fileExists(rxdata_path)) {
        std::cout << "Error: rxdata file not found: " << rxdata_path << std::endl;
        return 1;
    }
    
    // Expand glob patterns
    auto expanded_paths = expandGlobPatterns(script_patterns);
    
    // Filter valid .rb files
    std::vector<std::string> rb_files;
    for (const auto& path : expanded_paths) {
        if (!fileExists(path)) {
            std::cout << "Warning: File not found: " << path << std::endl;
            continue;
        }
        if (path.length() < 3 || path.substr(path.length() - 3) != ".rb") {
            std::cout << "Warning: Skipping non-.rb file: " << path << std::endl;
            continue;
        }
        rb_files.push_back(path);
    }
    
    if (rb_files.empty()) {
        std::cout << "Error: No valid .rb files to process" << std::endl;
        return 1;
    }
    
    std::cout << "\nProcessing " << rb_files.size() << " script(s)...\n" << std::endl;
    
    try {
        // Load scripts
        auto scripts = loadScripts(rxdata_path);
        
        // Process all scripts
        CompileStats stats;
        for (const auto& script_path : rb_files) {
            processSingleScript(script_path, scripts, stats);
        }
        
        // Save if there were updates
        std::string output_path;
        if (stats.updated > 0) {
            size_t last_dot = rxdata_path.find_last_of('.');
            if (last_dot != std::string::npos) {
                output_path = rxdata_path.substr(0, last_dot) + "_updated" + rxdata_path.substr(last_dot);
            } else {
                output_path = rxdata_path + "_updated";
            }
            
            // Create backup
            std::ifstream src(rxdata_path, std::ios::binary);
            std::ofstream dst(output_path, std::ios::binary);
            dst << src.rdbuf();
            src.close();
            dst.close();
            
            // Save updated scripts
            saveScripts(output_path, scripts);
        }
        
        printSummary(stats, output_path);
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}