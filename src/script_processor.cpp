#include "script_processor.hpp"
#include <regex>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <set>

std::vector<std::string> searchFunction(const std::vector<ScriptEntry>& scripts, 
                                        const std::string& function_name) {
    std::string pattern_str = "^\\s*def[ \\t]+(?:self\\.)?" + 
                              std::regex_replace(function_name, std::regex("[.^$|()\\[\\]{}*+?\\\\]"), "\\$&") + 
                              "\\s*(\\(|$)";
    std::regex pattern(pattern_str, std::regex::multiline);
    
    std::vector<std::string> results;
    
    for (const auto& entry : scripts) {
        if (std::regex_search(entry.code, pattern)) {
            results.push_back(entry.name);
        }
    }
    
    return results;
}

std::vector<std::string> listAllFunctions(const std::vector<ScriptEntry>& scripts) {
    std::regex function_pattern(R"(\bdef\s+(?:self\.)?([_\w][\w]*[!?]?))");
    std::regex string_pattern(R"((["\'])(?:\\.|(?!\1).)*\1)");
    std::regex comment_pattern(R"(#.*)");
    
    std::set<std::string> function_names;
    
    for (const auto& entry : scripts) {
        // Remove strings and comments
        std::string clean_code = std::regex_replace(entry.code, string_pattern, "");
        clean_code = std::regex_replace(clean_code, comment_pattern, "");
        
        // Extract function names
        std::sregex_iterator iter(clean_code.begin(), clean_code.end(), function_pattern);
        std::sregex_iterator end;
        
        for (; iter != end; ++iter) {
            std::string name = (*iter)[1].str();
            
            if (!name.empty() && 
                (std::isalpha(static_cast<unsigned char>(name[0])) || name[0] == '_') && 
                name != "end") {
                function_names.insert(name);
            }
        }
    }
    
    std::vector<std::string> result(function_names.begin(), function_names.end());
    std::sort(result.begin(), result.end(), [](const std::string& a, const std::string& b) {
        std::string a_lower = a;
        std::string b_lower = b;
        std::transform(a_lower.begin(), a_lower.end(), a_lower.begin(), ::tolower);
        std::transform(b_lower.begin(), b_lower.end(), b_lower.begin(), ::tolower);
        return a_lower < b_lower;
    });
    
    return result;
}

bool printScriptByName(const std::vector<ScriptEntry>& scripts, 
                       const std::string& target_name) {
    for (const auto& entry : scripts) {
        if (entry.name == target_name) {
            std::cout << "=== " << entry.name << " ===\n\n";
            std::cout << entry.code << std::endl;
            return true;
        }
    }
    
    std::cout << "Script named '" << target_name << "' not found." << std::endl;
    return false;
}

bool saveScriptByName(const std::vector<ScriptEntry>& scripts, 
                      const std::string& target_name, 
                      const std::string& output_dir) {
    for (const auto& entry : scripts) {
        if (entry.name == target_name) {
            std::string output_path = saveScriptToFile(entry.name, entry.code, output_dir);
            if (!output_path.empty()) {
                std::cout << "Script saved as: " << output_path << std::endl;
                return true;
            }
            return false;
        }
    }
    
    std::cout << "Script named '" << target_name << "' not found." << std::endl;
    return false;
}

int extractAllScripts(const std::string& rxdata_path, 
                      const std::string& output_root) {
    auto scripts = loadScripts(rxdata_path);
    std::string timestamp = getCurrentTimestamp();
    std::string output_dir = output_root + "/" + timestamp;
    
    int count = 0;
    for (const auto& entry : scripts) {
        if (!saveScriptToFile(entry.name, entry.code, output_dir).empty()) {
            count++;
        }
    }
    
    std::cout << "Extracted " << count << " scripts to: " << output_dir << std::endl;
    return count;
}

bool updateScript(std::vector<ScriptEntry>& scripts, 
                  const std::string& script_name, 
                  const std::vector<uint8_t>& new_code_bytes) {
    for (auto& entry : scripts) {
        if (entry.name == script_name) {
            std::string new_code(new_code_bytes.begin(), new_code_bytes.end());
            entry.code = new_code;
            entry.compressed_code = zlibCompress(new_code);
            std::cout << "Updated script: " << script_name << std::endl;
            return true;
        }
    }
    return false;
}

bool processSingleScript(const std::string& script_path, 
                         std::vector<ScriptEntry>& scripts,
                         CompileStats& stats) {
    // Get base filename without extension
    size_t last_slash = script_path.find_last_of("/\\");
    std::string filename = (last_slash != std::string::npos)
        ? script_path.substr(last_slash + 1)
        : script_path;

    // Compute dot *on the basename*, not on the full path
    size_t last_dot = filename.find_last_of('.');
    if (last_dot != std::string::npos && last_dot > 0) {
        filename = filename.substr(0, last_dot);
    }

    std::cout << "Processing: " << script_path << std::endl;

    // Read file ...
    std::ifstream file(script_path, std::ios::binary);
    if (!file) {
        std::cout << "  ✗ Error opening file" << std::endl;
        stats.error++;
        return false;
    }

    std::vector<uint8_t> new_code_bytes((std::istreambuf_iterator<char>(file)),
                                         std::istreambuf_iterator<char>());

    std::string original_name = findScriptByFilename(scripts, filename);
    if (original_name.empty()) {
        // Don't append ".rb" again—`filename` is already extension-less
        std::cout << "  ✗ Could not find matching script for '" << filename
                  << "' in rxdata file" << std::endl;
        stats.not_found++;
        return false;
    }

    if (updateScript(scripts, original_name, new_code_bytes)) {
        stats.updated++;
        return true;
    } else {
        stats.skipped++;
        return false;
    }
}