#include "ruby_marshal.hpp"
#include <fstream>
#include <stdexcept>
#include <cstring>

namespace RubyMarshal {

// Marshal format constants
constexpr uint8_t TYPE_NIL = '0';
constexpr uint8_t TYPE_TRUE = 'T';
constexpr uint8_t TYPE_FALSE = 'F';
constexpr uint8_t TYPE_FIXNUM = 'i';
constexpr uint8_t TYPE_ARRAY = '[';
constexpr uint8_t TYPE_STRING = '"';
constexpr uint8_t TYPE_SYMBOL = ':';
constexpr uint8_t TYPE_SYMLINK = ';';
constexpr uint8_t TYPE_OBJECT_LINK = '@';
constexpr uint8_t TYPE_USERDEF = 'u';
constexpr uint8_t TYPE_IVAR = 'I';

Reader::Reader(const std::string& filename) : pos_(0) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot open file: " + filename);
    }
    
    file.seekg(0, std::ios::end);
    size_t size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    data_.resize(size);
    file.read(reinterpret_cast<char*>(data_.data()), size);
    
    // Check marshal version
    if (data_.size() < 2 || data_[0] != 4 || data_[1] != 8) {
        throw std::runtime_error("Invalid marshal format");
    }
    pos_ = 2;
}

uint8_t Reader::readByte() {
    if (pos_ >= data_.size()) {
        throw std::runtime_error("Unexpected end of data");
    }
    return data_[pos_++];
}

int32_t Reader::readFixnum() {
    int8_t c = static_cast<int8_t>(readByte());
    
    if (c == 0) return 0;
    if (c > 5) return c - 5;
    if (c < -5) return c + 5;
    
    int32_t result = 0;
    if (c > 0) {
        for (int i = 0; i < c; i++) {
            result |= static_cast<int32_t>(readByte()) << (8 * i);
        }
    } else {
        for (int i = 0; i < -c; i++) {
            result |= static_cast<int32_t>(readByte()) << (8 * i);
        }
        result -= (1 << (8 * -c));
    }
    return result;
}

std::string Reader::readString(size_t length) {
    if (pos_ + length > data_.size()) {
        throw std::runtime_error("String read exceeds data bounds");
    }
    std::string result(reinterpret_cast<char*>(&data_[pos_]), length);
    pos_ += length;
    return result;
}

std::shared_ptr<Value> Reader::load() {
    symbols_.clear();
    objects_.clear();
    return readValue();
}

std::shared_ptr<Value> Reader::readValue() {
    uint8_t type = readByte();
    
    switch (type) {
        case TYPE_NIL:
            return std::make_shared<Value>(ValueData(nullptr));
        case TYPE_TRUE:
            return std::make_shared<Value>(ValueData(true));
        case TYPE_FALSE:
            return std::make_shared<Value>(ValueData(false));
        case TYPE_FIXNUM:
            return std::make_shared<Value>(ValueData(static_cast<int64_t>(readFixnum())));
        case TYPE_ARRAY:
            return readArray();
        case TYPE_STRING:
            return readRawString();
        case TYPE_SYMBOL:
            return readSymbol();
        case TYPE_SYMLINK: {
            int32_t idx = readFixnum();
            if (idx < 0 || idx >= static_cast<int32_t>(symbols_.size())) {
                throw std::runtime_error("Invalid symbol link");
            }
            return symbols_[idx];
        }
        case TYPE_OBJECT_LINK: {
            int32_t idx = readFixnum();
            if (idx < 0 || idx >= static_cast<int32_t>(objects_.size())) {
                throw std::runtime_error("Invalid object link");
            }
            return objects_[idx];
        }
        case TYPE_IVAR: {
            auto obj = readValue();
            int32_t num_vars = readFixnum();
            for (int32_t i = 0; i < num_vars; i++) {
                readValue(); // symbol (key)
                readValue(); // value
            }
            return obj;
        }
        case TYPE_USERDEF:
            return readUserDefined();
        default:
            throw std::runtime_error("Unsupported type: " + std::to_string(type));
    }
}

std::shared_ptr<Value> Reader::readArray() {
    int32_t length = readFixnum();
    std::vector<std::shared_ptr<Value>> arr;
    arr.reserve(length);
    
    auto result = std::make_shared<Value>(ValueData(arr));
    objects_.push_back(result);
    
    for (int32_t i = 0; i < length; i++) {
        result->asArray().push_back(readValue());
    }
    
    return result;
}

std::shared_ptr<Value> Reader::readRawString() {
    int32_t length = readFixnum();
    std::string str = readString(length);
    auto result = std::make_shared<Value>(ValueData(str));
    objects_.push_back(result);
    return result;
}

std::shared_ptr<Value> Reader::readSymbol() {
    int32_t length = readFixnum();
    std::string str = readString(length);
    auto result = std::make_shared<Value>(ValueData(str));
    symbols_.push_back(result);
    return result;
}

std::shared_ptr<Value> Reader::readUserDefined() {
    auto symbol = readValue(); // Class name symbol
    int32_t length = readFixnum();
    std::string data = readString(length);
    
    auto result = std::make_shared<Value>(ValueData(data));
    objects_.push_back(result);
    return result;
}

Writer::Writer(const std::string& filename) : filename_(filename) {
    buffer_.push_back(4);
    buffer_.push_back(8);
}

void Writer::writeByte(uint8_t b) {
    buffer_.push_back(b);
}

void Writer::writeFixnum(int32_t num) {
    if (num == 0) {
        writeByte(0);
    } else if (num > 0 && num < 123) {
        writeByte(static_cast<uint8_t>(num + 5));
    } else if (num < 0 && num > -123) {
        writeByte(static_cast<uint8_t>(num - 5));
    } else {
        // Full encoding
        int bytes_needed = 0;
        int32_t temp = num > 0 ? num : -num;
        while (temp > 0) {
            bytes_needed++;
            temp >>= 8;
        }
        
        writeByte(num > 0 ? bytes_needed : -bytes_needed);
        for (int i = 0; i < bytes_needed; i++) {
            writeByte((num >> (i * 8)) & 0xFF);
        }
    }
}

void Writer::writeString(const std::string& str) {
    writeFixnum(str.length());
    for (char c : str) {
        writeByte(static_cast<uint8_t>(c));
    }
}

void Writer::write(const std::shared_ptr<Value>& value) {
    symbols_.clear();
    writeValue(value);
    flush();
}

void Writer::writeValue(const std::shared_ptr<Value>& value) {
    if (value->isArray()) {
        writeArray(value->asArray());
    } else if (value->isString()) {
        writeByte(TYPE_STRING);
        writeString(value->asString());
    } else if (value->isInt()) {
        writeByte(TYPE_FIXNUM);
        writeFixnum(static_cast<int32_t>(value->asInt()));
    } else {
        writeByte(TYPE_NIL);
    }
}

void Writer::writeArray(const std::vector<std::shared_ptr<Value>>& arr) {
    writeByte(TYPE_ARRAY);
    writeFixnum(arr.size());
    for (const auto& item : arr) {
        writeValue(item);
    }
}

void Writer::flush() {
    std::ofstream file(filename_, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot write to file: " + filename_);
    }
    file.write(reinterpret_cast<char*>(buffer_.data()), buffer_.size());
}

} // namespace RubyMarshal