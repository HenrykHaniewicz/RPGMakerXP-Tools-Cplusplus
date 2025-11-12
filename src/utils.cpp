#include "utils.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <regex>
#include <sys/stat.h>
#include <zlib.h>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <glob.h>

std::string zlibDecompress(const std::vector<uint8_t>& compressed) {
    if (compressed.empty()) return "";
    
    z_stream stream;
    stream.zalloc = Z_NULL;
    stream.zfree = Z_NULL;
    stream.opaque = Z_NULL;
    stream.avail_in = compressed.size();
    stream.next_in = const_cast<uint8_t*>(compressed.data());
    
    if (inflateInit(&stream) != Z_OK) {
        throw std::runtime_error("Failed to initialize zlib decompression");
    }
    
    std::string result;
    char buffer[32768];
    
    int ret;
    do {
        stream.avail_out = sizeof(buffer);
        stream.next_out = reinterpret_cast<uint8_t*>(buffer);
        
        ret = inflate(&stream, Z_NO_FLUSH);
        if (ret != Z_OK && ret != Z_STREAM_END) {
            inflateEnd(&stream);
            throw std::runtime_error("Decompression error");
        }
        
        result.append(buffer, sizeof(buffer) - stream.avail_out);
    } while (ret != Z_STREAM_END);
    
    inflateEnd(&stream);
    return result;
}

std::vector<uint8_t> zlibCompress(const std::string& data) {
    z_stream stream;
    stream.zalloc = Z_NULL;
    stream.zfree = Z_NULL;
    stream.opaque = Z_NULL;
    
    if (deflateInit(&stream, Z_DEFAULT_COMPRESSION) != Z_OK) {
        throw std::runtime_error("Failed to initialize zlib compression");
    }
    
    stream.avail_in = data.size();
    stream.next_in = reinterpret_cast<uint8_t*>(const_cast<char*>(data.data()));
    
    std::vector<uint8_t> result;
    char buffer[32768];
    
    int ret;
    do {
        stream.avail_out = sizeof(buffer);
        stream.next_out = reinterpret_cast<uint8_t*>(buffer);
        
        ret = deflate(&stream, Z_FINISH);
        if (ret != Z_OK && ret != Z_STREAM_END) {
            deflateEnd(&stream);
            throw std::runtime_error("Compression error");
        }
        
        result.insert(result.end(), buffer, buffer + (sizeof(buffer) - stream.avail_out));
    } while (ret != Z_STREAM_END);
    
    deflateEnd(&stream);
    return result;
}

std::string normalizeScriptName(const std::string& name) {
    // In C++, strings are already UTF-8 compatible
    return name;
}

std::string sanitizeFilename(const std::string& name) {
    std::string normalized = normalizeScriptName(name);
    std::string sanitized;
    
    for (char c : normalized) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == ' ' || c == '_' || c == '-') {
            sanitized += c;
        } else {
            sanitized += '_';
        }
    }
    
    // Remove spaces adjacent to underscores
    sanitized = std::regex_replace(sanitized, std::regex("_\\s+"), "_");
    sanitized = std::regex_replace(sanitized, std::regex("\\s+_"), "_");
    
    return sanitized;
}

bool fileExists(const std::string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}

bool createDirectory(const std::string& path) {
    std::string current;
    for (size_t i = 0; i < path.length(); i++) {
        if (path[i] == '/' || i == path.length() - 1) {
            if (i == path.length() - 1 && path[i] != '/') {
                current += path[i];
            }
            if (!current.empty() && current != ".") {
                #ifdef _WIN32
                mkdir(current.c_str());
                #else
                mkdir(current.c_str(), 0755);
                #endif
            }
        }
        current += path[i];
    }
    return true;
}

std::string getCurrentTimestamp() {
    auto t = std::time(nullptr);
    auto tm = *std::localtime(&t);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d_%H-%M-%S");
    return oss.str();
}

std::vector<std::string> expandGlobPatterns(const std::vector<std::string>& patterns) {
    std::vector<std::string> result;
    
    for (const auto& pattern : patterns) {
        glob_t glob_result;
        memset(&glob_result, 0, sizeof(glob_result));
        
        int ret = glob(pattern.c_str(), GLOB_TILDE, nullptr, &glob_result);
        
        if (ret == 0) {
            for (size_t i = 0; i < glob_result.gl_pathc; ++i) {
                result.push_back(std::string(glob_result.gl_pathv[i]));
            }
        } else {
            // No match, add original pattern
            result.push_back(pattern);
        }
        
        globfree(&glob_result);
    }
    
    return result;
}

std::vector<ScriptEntry> loadScripts(const std::string& rxdata_path) {
    RubyMarshal::Reader reader(rxdata_path);
    auto root = reader.load();
    
    std::vector<ScriptEntry> scripts;
    
    if (!root->isArray()) {
        throw std::runtime_error("Invalid rxdata format: expected array");
    }
    
    for (const auto& entry_val : root->asArray()) {
        if (!entry_val->isArray() || entry_val->asArray().size() < 3) {
            continue;
        }
        
        ScriptEntry entry;
        const auto& arr = entry_val->asArray();
        
        if (arr[0]->isInt()) {
            entry.id = arr[0]->asInt();
        }
        
        if (arr[1]->isString()) {
            entry.name = arr[1]->asString();
        }
        
        if (arr[2]->isString()) {
            const std::string& compressed_str = arr[2]->asString();
            entry.compressed_code.assign(compressed_str.begin(), compressed_str.end());
            
            try {
                entry.code = zlibDecompress(entry.compressed_code);
            } catch (const std::exception& e) {
                std::cerr << "Failed to decompress script: " << entry.name 
                         << ", because of " << e.what() << std::endl;
                entry.code = "";
            }
        }
        
        scripts.push_back(entry);
    }
    
    return scripts;
}

void saveScripts(const std::string& rxdata_path, const std::vector<ScriptEntry>& scripts) {
    // Build marshal structure
    std::vector<std::shared_ptr<RubyMarshal::Value>> array;
    
    for (const auto& entry : scripts) {
        std::vector<std::shared_ptr<RubyMarshal::Value>> script_array;
        
        script_array.push_back(std::make_shared<RubyMarshal::Value>(
            RubyMarshal::ValueData(entry.id)));
        script_array.push_back(std::make_shared<RubyMarshal::Value>(
            RubyMarshal::ValueData(entry.name)));
        
        std::string compressed_str(entry.compressed_code.begin(), entry.compressed_code.end());
        script_array.push_back(std::make_shared<RubyMarshal::Value>(
            RubyMarshal::ValueData(compressed_str)));
        
        array.push_back(std::make_shared<RubyMarshal::Value>(
            RubyMarshal::ValueData(script_array)));
    }
    
    auto root = std::make_shared<RubyMarshal::Value>(RubyMarshal::ValueData(array));
    
    RubyMarshal::Writer writer(rxdata_path);
    writer.write(root);
}

std::string findScriptByFilename(const std::vector<ScriptEntry>& scripts, const std::string& filename) {
    for (const auto& entry : scripts) {
        std::string normalized = normalizeScriptName(entry.name);
        std::string sanitized = sanitizeFilename(normalized);
        
        if (sanitized == filename) {
            return entry.name;
        }
    }
    return "";
}

std::string saveScriptToFile(const std::string& script_name, 
                             const std::string& script_code, 
                             const std::string& output_dir) {
    std::string normalized = normalizeScriptName(script_name);
    std::string safe_name = sanitizeFilename(normalized);
    
    // Skip empty names
    std::string temp = safe_name;
    temp.erase(std::remove_if(temp.begin(), temp.end(), 
        [](char c) { return c == '_' || c == '-' || std::isspace(c); }), temp.end());
    
    if (temp.empty()) {
        return "";
    }
    
    createDirectory(output_dir);
    std::string output_path = output_dir + "/" + safe_name + ".rb";
    
    std::ofstream file(output_path);
    if (!file) {
        std::cerr << "Failed to save script '" << script_name << "'" << std::endl;
        return "";
    }
    
    file << script_code;
    return output_path;
}