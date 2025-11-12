#ifndef RUBY_MARSHAL_HPP
#define RUBY_MARSHAL_HPP

#include <string>
#include <vector>
#include <memory>
#include <variant>
#include <map>
#include <cstdint>

namespace RubyMarshal {

// Forward declaration
class Value;

// Variant type to hold different Ruby types
using ValueData = std::variant<
    std::nullptr_t,
    bool,
    int64_t,
    double,
    std::string,
    std::vector<std::shared_ptr<Value>>,
    std::map<std::string, std::shared_ptr<Value>>
>;

class Value {
public:
    ValueData data;
    
    Value() : data(nullptr) {}
    explicit Value(ValueData d) : data(std::move(d)) {}
    
    bool isArray() const { return std::holds_alternative<std::vector<std::shared_ptr<Value>>>(data); }
    bool isString() const { return std::holds_alternative<std::string>(data); }
    bool isInt() const { return std::holds_alternative<int64_t>(data); }
    
    std::vector<std::shared_ptr<Value>>& asArray() { return std::get<std::vector<std::shared_ptr<Value>>>(data); }
    const std::vector<std::shared_ptr<Value>>& asArray() const { return std::get<std::vector<std::shared_ptr<Value>>>(data); }
    std::string& asString() { return std::get<std::string>(data); }
    const std::string& asString() const { return std::get<std::string>(data); }
    int64_t asInt() const { return std::get<int64_t>(data); }
};

class Reader {
public:
    explicit Reader(const std::string& filename);
    std::shared_ptr<Value> load();
    
private:
    std::vector<uint8_t> data_;
    size_t pos_;
    std::vector<std::shared_ptr<Value>> symbols_;
    std::vector<std::shared_ptr<Value>> objects_;
    
    uint8_t readByte();
    int32_t readFixnum();
    std::string readString(size_t length);
    std::shared_ptr<Value> readValue();
    std::shared_ptr<Value> readArray();
    std::shared_ptr<Value> readRawString();
    std::shared_ptr<Value> readSymbol();
    std::shared_ptr<Value> readUserDefined();
};

class Writer {
public:
    explicit Writer(const std::string& filename);
    void write(const std::shared_ptr<Value>& value);
    
private:
    std::string filename_;
    std::vector<uint8_t> buffer_;
    std::map<std::string, int> symbols_;
    
    void writeByte(uint8_t b);
    void writeFixnum(int32_t num);
    void writeString(const std::string& str);
    void writeValue(const std::shared_ptr<Value>& value);
    void writeArray(const std::vector<std::shared_ptr<Value>>& arr);
    void flush();
};

} // namespace RubyMarshal

#endif // RUBY_MARSHAL_HPP