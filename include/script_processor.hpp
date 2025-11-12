#ifndef SCRIPT_PROCESSOR_HPP
#define SCRIPT_PROCESSOR_HPP

#include <string>
#include <vector>
#include <set>
#include "utils.hpp"

// Search for function definition across all scripts
std::vector<std::string> searchFunction(const std::vector<ScriptEntry>& scripts, 
                                        const std::string& function_name);

// List all functions defined across all scripts
std::vector<std::string> listAllFunctions(const std::vector<ScriptEntry>& scripts);

// Print script by name
bool printScriptByName(const std::vector<ScriptEntry>& scripts, 
                       const std::string& target_name);

// Save script by name
bool saveScriptByName(const std::vector<ScriptEntry>& scripts, 
                      const std::string& target_name, 
                      const std::string& output_dir = "./saved");

// Extract all scripts
int extractAllScripts(const std::string& rxdata_path, 
                      const std::string& output_root = "saved");

// Update script in scripts list
bool updateScript(std::vector<ScriptEntry>& scripts, 
                  const std::string& script_name, 
                  const std::vector<uint8_t>& new_code_bytes);

struct CompileStats {
    int updated = 0;
    int skipped = 0;
    int not_found = 0;
    int error = 0;
};

// Process single script file for compilation
bool processSingleScript(const std::string& script_path, 
                         std::vector<ScriptEntry>& scripts,
                         CompileStats& stats);

#endif // SCRIPT_PROCESSOR_HPP