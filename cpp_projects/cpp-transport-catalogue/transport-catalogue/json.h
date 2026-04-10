#pragma once

#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <variant>
#include <cassert>
#include <sstream>
#include <string_view>

namespace json {

    class Node;
    // Сохраните объявления Dict и Array без изменения
    using Dict = std::map<std::string, Node>;
    using Array = std::vector<Node>;

    // Эта ошибка должна выбрасываться при ошибках парсинга JSON
    class ParsingError : public std::runtime_error {
    public:
        using runtime_error::runtime_error;
    };

    class Node {
    public:
        using Value = std::variant<std::nullptr_t, Array, Dict, bool, int, double, std::string>;

        Node() : data_(nullptr) {}

        Node(Array array);
        Node(Dict map);
        Node(int value);
        Node(std::string value);
        Node(double value);
        Node(bool value);
        Node(std::nullptr_t value);
        Node(Value value);

        bool IsInt() const;
        bool IsDouble() const;
        bool IsPureDouble() const;
        bool IsBool() const;
        bool IsString() const;
        bool IsNull() const;
        bool IsArray() const;
        bool IsMap() const;

        bool AsBool() const;
        double AsDouble() const;
        const Array& AsArray() const;
        const Dict& AsMap() const;
        int AsInt() const;
        const std::string& AsString() const;

        const Value& GetValue() const { return data_; }
        Value& GetValue() { return data_; }

        bool operator==(const Node& rhs) const;
        bool operator!=(const Node& rhs) const;

    private:
        Value data_;
    };

    class Document {
    public:
        explicit Document(Node root);

        const Node& GetRoot() const;

        bool operator==(const Document& rhs) const {
            return root_ == rhs.root_;
        }

        bool operator!=(const Document& rhs) const {
            return !(*this == rhs);
        }

    private:
        Node root_;
    };

    Document Load(std::istream& input);

    void Print(const Document& doc, std::ostream& output);

    // Forward declarations for printing
    struct PrintContext;
    void PrintNode(const Node& node, const PrintContext& ctx);
    void PrintValue(int value, const PrintContext& ctx);
    void PrintValue(double value, const PrintContext& ctx);
    void PrintValue(std::nullptr_t, const PrintContext& ctx);
    void PrintValue(bool value, const PrintContext& ctx);
    void PrintValue(const std::string& value, const PrintContext& ctx);
    void PrintValue(const Array& array, const PrintContext& ctx);
    void PrintValue(const Dict& map, const PrintContext& ctx);

}  // namespace json