#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace {

enum class VariableType {
    kInt,
    kString,
};

struct Variable {
    VariableType type;
    std::variant<int, std::string> value;
};

bool IsValidIdentifier(const std::string& name) {
    if (name.empty()) {
        return false;
    }
    const unsigned char first = static_cast<unsigned char>(name[0]);
    if (!(std::isalpha(first) != 0 || name[0] == '_')) {
        return false;
    }
    for (char ch : name) {
        const unsigned char uch = static_cast<unsigned char>(ch);
        if (!(std::isalnum(uch) != 0 || ch == '_')) {
            return false;
        }
    }
    return true;
}

bool TryParseInt(const std::string& text, int* value) {
    if (text.empty()) {
        return false;
    }
    size_t index = 0;
    if (text[0] == '+' || text[0] == '-') {
        if (text.size() == 1) {
            return false;
        }
        index = 1;
    }
    for (; index < text.size(); ++index) {
        if (!std::isdigit(static_cast<unsigned char>(text[index]))) {
            return false;
        }
    }
    try {
        *value = std::stoi(text);
        return true;
    } catch (...) {
        return false;
    }
}

bool IsStringLiteral(const std::string& text) {
    return text.size() >= 2 && text.front() == '"' && text.back() == '"';
}

std::string ParseStringLiteral(const std::string& text) {
    return text.substr(1, text.size() - 2);
}

class ScopeSimulator {
public:
    ScopeSimulator() : scopes_(1) {}

    void Indent() {
        scopes_.emplace_back();
    }

    bool Dedent() {
        if (scopes_.size() == 1) {
            return false;
        }
        scopes_.pop_back();
        return true;
    }

    bool Declare(const std::string& type_text,
                 const std::string& name,
                 const std::string& literal) {
        if (!IsValidIdentifier(name)) {
            return false;
        }
        auto& current_scope = scopes_.back();
        if (current_scope.find(name) != current_scope.end()) {
            return false;
        }
        Variable variable;
        if (type_text == "int") {
            int parsed_value = 0;
            if (!TryParseInt(literal, &parsed_value)) {
                return false;
            }
            variable.type = VariableType::kInt;
            variable.value = parsed_value;
        } else if (type_text == "string") {
            if (!IsStringLiteral(literal)) {
                return false;
            }
            variable.type = VariableType::kString;
            variable.value = ParseStringLiteral(literal);
        } else {
            return false;
        }
        current_scope.emplace(name, std::move(variable));
        return true;
    }

    bool Add(const std::string& result_name,
             const std::string& left_name,
             const std::string& right_name) {
        Variable* result = Lookup(result_name);
        Variable* left = Lookup(left_name);
        Variable* right = Lookup(right_name);
        if (result == nullptr || left == nullptr || right == nullptr) {
            return false;
        }
        if (result->type != left->type || left->type != right->type) {
            return false;
        }
        if (result->type == VariableType::kInt) {
            result->value = std::get<int>(left->value) + std::get<int>(right->value);
        } else {
            result->value = std::get<std::string>(left->value) + std::get<std::string>(right->value);
        }
        return true;
    }

    bool SelfAdd(const std::string& name, const std::string& literal) {
        Variable* variable = Lookup(name);
        if (variable == nullptr) {
            return false;
        }
        if (variable->type == VariableType::kInt) {
            int parsed_value = 0;
            if (!TryParseInt(literal, &parsed_value)) {
                return false;
            }
            std::get<int>(variable->value) += parsed_value;
            return true;
        }
        if (!IsStringLiteral(literal)) {
            return false;
        }
        std::get<std::string>(variable->value) += ParseStringLiteral(literal);
        return true;
    }

    bool Print(const std::string& name, std::string* output) {
        Variable* variable = Lookup(name);
        if (variable == nullptr) {
            return false;
        }
        *output = name;
        output->push_back(':');
        if (variable->type == VariableType::kInt) {
            *output += std::to_string(std::get<int>(variable->value));
        } else {
            *output += std::get<std::string>(variable->value);
        }
        return true;
    }

private:
    Variable* Lookup(const std::string& name) {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto found = it->find(name);
            if (found != it->end()) {
                return &found->second;
            }
        }
        return nullptr;
    }

    std::vector<std::unordered_map<std::string, Variable>> scopes_;
};

}  // namespace

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    ScopeSimulator simulator;
    std::string line;
    std::string output;
    output.reserve(32);

    std::getline(std::cin, line);

    for (int i = 0; i < n; ++i) {
        std::getline(std::cin, line);
        std::istringstream iss(line);
        std::string command;
        iss >> command;
        bool ok = false;
        if (command == "Indent") {
            simulator.Indent();
            ok = true;
        } else if (command == "Dedent") {
            ok = simulator.Dedent();
        } else if (command == "Declare") {
            std::string type_text;
            std::string name;
            std::string literal;
            iss >> type_text >> name;
            std::getline(iss >> std::ws, literal);
            ok = simulator.Declare(type_text, name, literal);
        } else if (command == "Add") {
            std::string result_name;
            std::string left_name;
            std::string right_name;
            iss >> result_name >> left_name >> right_name;
            ok = simulator.Add(result_name, left_name, right_name);
        } else if (command == "SelfAdd") {
            std::string name;
            std::string literal;
            iss >> name;
            std::getline(iss >> std::ws, literal);
            ok = simulator.SelfAdd(name, literal);
        } else if (command == "Print") {
            std::string name;
            iss >> name;
            ok = simulator.Print(name, &output);
            if (ok) {
                std::cout << output << '\n';
            }
        }

        if (!ok) {
            std::cout << "Invalid operation\n";
        }
    }

    return 0;
}
