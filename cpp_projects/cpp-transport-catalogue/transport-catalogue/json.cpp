#include "json.h"

using namespace std;

namespace json {

    namespace {

        Node LoadNode(istream& input);

        Node LoadArray(istream& input) {
            Array result;

            for (char c; input >> c && c != ']';) {
                if (c != ',') {
                    input.putback(c);
                }
                result.push_back(LoadNode(input));
            }

            if (input.eof()) {
                throw ParsingError("Array is not closed");
            }

            return Node(move(result));
        }

        using Number = std::variant<int, double>;

        Number LoadNumber(std::istream& input) {
            using namespace std::literals;

            std::string parsed_num;

            // Считывает в parsed_num очередной символ из input
            auto read_char = [&parsed_num, &input] {
                parsed_num += static_cast<char>(input.get());
                if (!input) {
                    throw ParsingError("Failed to read number from stream"s);
                }
                };

            // Считывает одну или более цифр в parsed_num из input
            auto read_digits = [&input, read_char] {
                if (!std::isdigit(input.peek())) {
                    throw ParsingError("A digit is expected"s);
                }
                while (std::isdigit(input.peek())) {
                    read_char();
                }
                };

            if (input.peek() == '-') {
                read_char();
            }
            // Парсим целую часть числа
            if (input.peek() == '0') {
                read_char();
                // После 0 в JSON не могут идти другие цифры
            }
            else {
                read_digits();
            }

            bool is_int = true;
            // Парсим дробную часть числа
            if (input.peek() == '.') {
                read_char();
                read_digits();
                is_int = false;
            }

            // Парсим экспоненциальную часть числа
            if (int ch = input.peek(); ch == 'e' || ch == 'E') {
                read_char();
                if (ch = input.peek(); ch == '+' || ch == '-') {
                    read_char();
                }
                read_digits();
                is_int = false;
            }

            try {
                if (is_int) {
                    // Сначала пробуем преобразовать строку в int
                    try {
                        return std::stoi(parsed_num);
                    }
                    catch (...) {
                        // В случае неудачи, например, при переполнении,
                        // код ниже попробует преобразовать строку в double
                    }
                }
                return std::stod(parsed_num);
            }
            catch (...) {
                throw ParsingError("Failed to convert "s + parsed_num + " to number"s);
            }
        }

        // Считывает содержимое строкового литерала JSON-документа
        // Функцию следует использовать после считывания открывающего символа ":
        std::string LoadString(std::istream& input) {
            using namespace std::literals;

            auto it = std::istreambuf_iterator<char>(input);
            auto end = std::istreambuf_iterator<char>();
            std::string s;
            while (true) {
                if (it == end) {
                    // Поток закончился до того, как встретили закрывающую кавычку?
                    throw ParsingError("String parsing error");
                }
                const char ch = *it;
                if (ch == '"') {
                    // Встретили закрывающую кавычку
                    ++it;
                    break;
                }
                else if (ch == '\\') {
                    // Встретили начало escape-последовательности
                    ++it;
                    if (it == end) {
                        // Поток завершился сразу после символа обратной косой черты
                        throw ParsingError("String parsing error");
                    }
                    const char escaped_char = *(it);
                    // Обрабатываем одну из последовательностей: \\, \n, \t, \r, \"
                    switch (escaped_char) {
                    case 'n':
                        s.push_back('\n');
                        break;
                    case 't':
                        s.push_back('\t');
                        break;
                    case 'r':
                        s.push_back('\r');
                        break;
                    case '"':
                        s.push_back('"');
                        break;
                    case '\\':
                        s.push_back('\\');
                        break;
                    default:
                        // Встретили неизвестную escape-последовательность
                        throw ParsingError("Unrecognized escape sequence \\"s + escaped_char);
                    }
                }
                else if (ch == '\n' || ch == '\r') {
                    // Строковый литерал внутри- JSON не может прерываться символами \r или \n
                    throw ParsingError("Unexpected end of line"s);
                }
                else {
                    // Просто считываем очередной символ и помещаем его в результирующую строку
                    s.push_back(ch);
                }
                ++it;
            }

            return s;
        }

        Node LoadDict(istream& input) {
            Dict result;

            for (char c; input >> c && c != '}';) {
                if (c == ',') {
                    input >> c;
                }

                string key = LoadString(input);
                input >> c;
                result.insert({ move(key), LoadNode(input) });
            }

            if (input.eof()) {
                throw ParsingError("Dict is not closed");
            }

            return Node(move(result));
        }

        // В безымянном namespace добавить:
        Node LoadBoolOrNull(std::istream& input) {
            using namespace std::literals;

            std::string value;
            char c;

            // Считываем последовательность букв
            while (input.get(c) && std::isalpha(c)) {
                value.push_back(c);
                // Проверяем, не является ли накопленное значение ключевым словом
                if (value == "true" || value == "false" || value == "null") {
                    // Если да, проверим, идет ли дальше буква
                    int next_char = input.peek();
                    if (std::isalpha(next_char)) {
                        // Следующий символ - буква, значит, это не валидное ключевое слово (например, "trueX")
                        // Добавим эту букву к value и выбросим ошибку
                        value += static_cast<char>(input.get());
                        // Теперь value = "trueX", "falseX", "nullX" и т.д.
                        throw ParsingError("Invalid value: "s + value);
                    }
                    // Если следующий символ не буква, это валидное ключевое слово.
                    // Цикл завершится на следующей итерации, так как isalpha вернет false.
                    break; // Явно выходим, так как нашли ключевое слово
                }
                // Если накопленное значение не совпадает, продолжаем считывать
            }

            // Проверяем, что получили в итоге
            if (value == "true") {
                return Node(true);
            }
            else if (value == "false") {
                return Node(false);
            }
            else if (value == "null") {
                return Node(nullptr);
            }
            else {
                // Если не совпало ни с одним из ожидаемых, бросаем ошибку
                throw ParsingError("Invalid value: "s + value);
            }
        }

        Node LoadNode(istream& input) {
            char c;
            input >> c;

            if (c == '[') {
                return Node(LoadArray(input));
            }
            else if (c == '{') {
                return Node(LoadDict(input));
            }
            else if (c == '"') {
                return Node(LoadString(input));
            }
            else if (c == 't' || c == 'f' || c == 'n') {
                // Обработка true, false, null
                input.putback(c);
                return LoadBoolOrNull(input);
            }
            else {
                input.putback(c);
                Number number_value = LoadNumber(input);
                if (std::holds_alternative<int>(number_value)) {
                    return Node(std::get<int>(number_value));
                }
                else {
                    return Node(std::get<double>(number_value));
                }
            }
        }

    }  // namespace

    Node::Node(Array array)
        : data_(move(array)) {
    }

    Node::Node(Dict map)
        : data_(move(map)) {
    }

    Node::Node(int value)
        : data_(value) {
    }

    Node::Node(string value)
        : data_(move(value)) {
    }

    Node::Node(double value)
        : data_(value) {
    }

    Node::Node(bool value)
        : data_(value) {
    }

    Node::Node(std::nullptr_t)
        : data_(nullptr) {
    }

    Node::Node(Value value)
        : data_(std::move(value)) {
    }

    bool Node::IsInt() const {
        return holds_alternative<int>(data_);
    }

    bool Node::IsDouble() const {
        return (holds_alternative<int>(data_) || holds_alternative<double>(data_));
    }

    bool Node::IsPureDouble() const {
        return holds_alternative<double>(data_);
    }

    bool Node::IsBool() const {
        return holds_alternative<bool>(data_);
    }

    bool Node::IsString() const {
        return holds_alternative<string>(data_);
    }

    bool Node::IsNull() const {
        return holds_alternative<nullptr_t>(data_);
    }

    bool Node::IsArray() const {
        return holds_alternative<Array>(data_);
    }

    bool Node::IsMap() const {
        return holds_alternative<Dict>(data_);
    }

    const Array& Node::AsArray() const {
        if (const auto* value_ptr = get_if<Array>(&data_)) {
            return *value_ptr;
        }
        else {
            throw std::logic_error("logic_error");
        }
    }

    const Dict& Node::AsMap() const {
        if (const auto* value_ptr = get_if<Dict>(&data_)) {
            return *value_ptr;
        }
        else {
            throw std::logic_error("logic_error");
        }
    }

    int Node::AsInt() const {
        if (const auto* value_ptr = get_if<int>(&data_)) {
            return *value_ptr;
        }
        else {
            throw std::logic_error("logic_error");
        }
    }

    const string& Node::AsString() const {
        if (const auto* value_ptr = get_if<string>(&data_)) {
            return *value_ptr;
        }
        else {
            throw std::logic_error("logic_error");
        }
    }

    bool Node::AsBool() const {
        if (const auto* value_ptr = get_if<bool>(&data_)) {
            return *value_ptr;
        }
        else {
            throw std::logic_error("logic_error");
        }
    }

    double Node::AsDouble() const {
        if (const auto* value_ptr = get_if<double>(&data_)) {
            return *value_ptr;
        }
        else if (const auto* int_ptr = get_if<int>(&data_)) {
            return static_cast<double>(*int_ptr);
        }
        else {
            throw std::logic_error("Node is not a Double or Int");
        }
    }

    bool Node::operator==(const Node& rhs) const {
        return data_ == rhs.data_;
    }
    bool Node::operator!=(const Node& rhs) const {
        return !(*this == rhs);
    }

    Document::Document(Node root)
        : root_(move(root)) {
    }

    const Node& Document::GetRoot() const {
        return root_;
    }

    Document Load(istream& input) {
        return Document{ LoadNode(input) };
    }

    // Контекст вывода, хранит ссылку на поток вывода и текущий отсуп
    struct PrintContext {
        std::ostream& out;
        int indent_step = 4;
        int indent = 0;

        void PrintIndent() const {
            for (int i = 0; i < indent; ++i) {
                out.put(' ');
            }
        }

        // Возвращает новый контекст вывода с увеличенным смещением
        PrintContext Indented() const {
            return { out, indent_step, indent_step + indent };
        }
    };

    void PrintValue(int value, const PrintContext& ctx) {
        ctx.out << value;
    }

    void PrintValue(double value, const PrintContext& ctx) {
        ctx.out << value;
    }

    // Перегрузка функции PrintValue для вывода значений null
    void PrintValue(std::nullptr_t, const PrintContext& ctx) {
        ctx.out << "null";
    }

    void PrintValue(bool value, const PrintContext& ctx) {
        ctx.out << (value ? "true" : "false");
    }

    void PrintValue(const string& value, const PrintContext& ctx) {
        ctx.out << '\"';
        for (char c : value) {
            switch (c) {
            case '\n': ctx.out << "\\n"; break;
            case '\r': ctx.out << "\\r"; break;
            case '\"': ctx.out << "\\\""; break;
            case '\t': ctx.out << "\\t"; break;
            case '\\': ctx.out << "\\\\"; break;
            default: ctx.out << c; break;
            }
        }
        ctx.out << '\"';
    }

    void PrintValue(const Array& array, const PrintContext& ctx) {
        ctx.out << '[';
        bool is_first = true;
        for (const auto& item : array) {
            ctx.out << (is_first ? "" : ",");
            is_first = false;
            PrintNode(item, ctx);
        }
        ctx.out << ']';
    }

    void PrintValue(const Dict& map, const PrintContext& ctx) {
        ctx.out << '{';
        bool is_first = true;
        for (const auto& [key, value] : map) {
            ctx.out << (is_first ? "" : ",");
            is_first = false;
            PrintValue(key, ctx);
            ctx.out << ':';
            PrintNode(value, ctx);
        }
        ctx.out << '}';
    }

    void PrintNode(const Node& node, const PrintContext& ctx) {
        std::visit(
            [&ctx](const auto& value) { PrintValue(value, ctx); },
            node.GetValue());
    }

    void Print(const Document& doc, std::ostream& output) {
        PrintContext ctx{ output };
        PrintNode(doc.GetRoot(), ctx);
    }

}  // namespace json