#ifndef UTILS_HPP
#define UTILS_HPP

#include <string>
#include <vector>
#include <memory>
#include "ruby_marshal.hpp"

struct ScriptEntry {
    int64_t id;
    std::string name;
    std::string code;  // Decompressed code
    std::vector<uint8_t> compressed_code;  // Original compressed code
};

// Load scripts from .rxdata file
std::vector<ScriptEntry> loadScripts(const std::string& rxdata_path);

// Save scripts to .rxdata file
void saveScripts(const std::string& rxdata_path, const std::vector<ScriptEntry>& scripts);

// Sanitize filename for saving
std::string sanitizeFilename(const std::string& name);

// Normalize script name (handle encoding issues)
std::string normalizeScriptName(const std::string& name);

// Find script by sanitized filename
std::string findScriptByFilename(const std::vector<ScriptEntry>& scripts, const std::string& filename);

// Save a single script to file
std::string saveScriptToFile(const std::string& script_name, 
                             const std::string& script_code, 
                             const std::string& output_dir);

// Decompress zlib data
std::string zlibDecompress(const std::vector<uint8_t>& compressed);

// Compress zlib data
std::vector<uint8_t> zlibCompress(const std::string& data);

// Check if file exists
bool fileExists(const std::string& path);

// Create directory (recursive)
bool createDirectory(const std::string& path);

// Get current timestamp string
std::string getCurrentTimestamp();

// Expand glob patterns
std::vector<std::string> expandGlobPatterns(const std::vector<std::string>& patterns);

#endif // UTILS_HPP