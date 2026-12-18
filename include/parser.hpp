#pragma once

#include <iostream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <sstream>
#include <type_traits>
#include <cassert>

namespace cmd_line_parser {

template <typename>
inline constexpr bool unsupported_type = false;

template <typename T>
T parse(std::string const& value) {
    if constexpr (std::is_same<T, std::string>::value) {
        return value;
    } else if constexpr (std::is_same<T, char>::value || std::is_same<T, signed char>::value ||
                         std::is_same<T, unsigned char>::value) {
        return value.front();
    } else if constexpr (std::is_same<T, int>::value || std::is_same<T, short int>::value) {
        return std::strtol(value.c_str(), nullptr, 10);
    } else if constexpr (std::is_same<T, unsigned int>::value ||
                         std::is_same<T, unsigned short int>::value) {
        return std::strtoul(value.c_str(), nullptr, 10);
    } else if constexpr (std::is_same<T, long int>::value ||
                         std::is_same<T, long long int>::value) {
        return std::strtoll(value.c_str(), nullptr, 10);
    } else if constexpr (std::is_same<T, unsigned long int>::value ||
                         std::is_same<T, unsigned long long int>::value) {
        return std::strtoull(value.c_str(), nullptr, 10);
    } else if constexpr (std::is_same<T, float>::value || std::is_same<T, double>::value ||
                         std::is_same<T, long double>::value) {
        return std::strtod(value.c_str(), nullptr);
    } else if constexpr (std::is_same<T, bool>::value) {
        std::istringstream stream(value);
        bool ret;
        if (value == "true" || value == "false") {
            stream >> std::boolalpha >> ret;
        } else {
            stream >> std::noboolalpha >> ret;
        }
        return ret;
    } else {
        static_assert(unsupported_type<T>, "unsupported type");
    }
}

struct default_parse {
    template <typename T>
    static T parse(std::string const& value) {
        return cmd_line_parser::parse<T>(value);
    }
};

struct parse_big_number {
    template <typename T>
    static T parse(std::string const& value) {
        static_assert(std::is_arithmetic<T>::value && !std::is_same<T, bool>::value &&
                          !std::is_same<T, char>::value && !std::is_same<T, signed char>::value &&
                          !std::is_same<T, unsigned char>::value,
                      "parse_big_number requires a numeric type other than bool or char");

        if (value.empty()) return cmd_line_parser::parse<T>(value);

        long long multiplier = 1;
        std::string prefix = value;
        switch (value.back()) {
            case 'k':
                multiplier = 1'000;
                prefix.pop_back();
                break;
            case 'M':
                multiplier = 1'000'000;
                prefix.pop_back();
                break;
            case 'B':
                multiplier = 1'000'000'000;
                prefix.pop_back();
                break;
            default:
                auto contains_suffixes = (value.back() >= 'A' && value.back() <= 'Z') ||
                                         (value.back() >= 'a' && value.back() <= 'z');
                if (contains_suffixes) {
                    throw std::runtime_error("unsupported numeric suffix: '" +
                                             std::string(1, value.back()) + "'");
                }
                break;
        }

        return cmd_line_parser::parse<T>(prefix) * multiplier;
    }
};

struct parse_bytes {
    template <typename T>
    static T parse(std::string const& value) {
        static_assert(std::is_arithmetic<T>::value && !std::is_same<T, bool>::value &&
                          !std::is_same<T, char>::value && !std::is_same<T, signed char>::value &&
                          !std::is_same<T, unsigned char>::value,
                      "parse_bytes requires a numeric type other than bool or char");

        if (value.empty()) return cmd_line_parser::parse<T>(value);

        long long multiplier = 1;
        std::string prefix = value;

        if (value.size() >= 2) {
            std::string suffix = value.substr(value.size() - 2);
            if (suffix == "kB") {
                multiplier = 1LL << 10;
                prefix.resize(prefix.size() - 2);
            } else if (suffix == "MB") {
                multiplier = 1LL << 20;
                prefix.resize(prefix.size() - 2);
            } else if (suffix == "GB") {
                multiplier = 1LL << 30;
                prefix.resize(prefix.size() - 2);
            } else if (suffix == "TB") {
                multiplier = 1LL << 40;
                prefix.resize(prefix.size() - 2);
            }
        }

        auto contains_suffixes = (value.back() >= 'A' && value.back() <= 'Z') ||
                                 (value.back() >= 'a' && value.back() <= 'z');
        if (prefix == value && contains_suffixes) {
            throw std::runtime_error("unsupported numeric suffix: '" +
                                     std::string(1, value.back()) + "'");
        }

        return cmd_line_parser::parse<T>(prefix) * multiplier;
    }
};

struct parser {
    parser(int argc, char** argv)
        : m_argc(argc)
        , m_argv(argv)
        , m_required(0)
        , m_required_positionals(0) {}

    struct cmd {
        std::string shorthand, value, descr;
        bool is_required, is_boolean;
    };

    bool parse() {
        assert(m_argc > 0);
        int num_required = 0;
        std::unordered_set<std::string> parsed_shorthands;
        parsed_shorthands.reserve(m_argc);

        int i = 1;
        m_values.clear();
        size_t positional_id = 0;
        for (; i != m_argc && m_argv[i][0] != '-'; ++i, ++positional_id) {
            if (m_variadic && positional_id >= m_positionals.size() - 1) {
                m_values.emplace_back(m_argv[i]);
                if (positional_id >= m_positionals.size()) continue;
            }
            if (positional_id == m_positionals.size()) {
                std::cerr << "== error: too many positional arguments" << std::endl;
                return abort();
            }
            m_cmds[m_positionals[positional_id]].value = m_argv[i];
        }

        if (positional_id < m_required_positionals) return abort();

        for (; i != m_argc; ++i) {
            std::string parsed(m_argv[i]);
            if (parsed == "-h" || parsed == "--help") return abort();
            int id = 0;
            if (const auto it = m_shorthands.find(parsed); it == m_shorthands.end()) {
                std::cerr << "== error: shorthand '" + parsed + "' not found" << std::endl;
                return abort();
            } else {
                if (const auto it = parsed_shorthands.find(parsed); it != parsed_shorthands.end()) {
                    std::cerr << "== error: shorthand '" + parsed + "' already parsed" << std::endl;
                    return abort();
                }
                parsed_shorthands.emplace(parsed);
                id = (*it).second;
            }
            assert(static_cast<size_t>(id) < m_names.size());
            auto const& name = m_names[id];
            auto& cmd = m_cmds[name];
            if (cmd.is_required) num_required += 1;
            if (cmd.is_boolean) {
                parsed = "true";
            } else {
                ++i;
                if (i == m_argc) { return abort(); }
                parsed = m_argv[i];
            }
            cmd.value = parsed;
        }

        if (num_required != m_required) return abort();

        return true;
    }

    void help() const {
        std::cerr << "Usage: " << m_argv[0];
        for (auto const& name : m_positionals) {
            auto const& cmd = m_cmds.at(name);
            std::cerr << (cmd.is_required ? " <" : " [<") << name << ">";
            if (m_variadic && name == m_positionals.back()) std::cerr << "...";
            if (!cmd.is_required) std::cerr << "]";
        }

        const auto print_named = [this](bool with_description) {
            for (size_t i = 0; i != m_names.size(); ++i) {
                auto const& cmd = m_cmds.at(m_names[i]);
                std::cerr << " [" << cmd.shorthand;
                if (!cmd.is_boolean) std::cerr << " " << m_names[i];
                std::cerr << "]";
                if (with_description) {
                    std::cerr << "\n\t" << (cmd.is_required ? "REQUIRED: " : "") << cmd.descr
                              << "\n\n";
                }
            }
        };
        print_named(false);
        std::cerr << " [-h,--help]\n\n";

        for (auto const& name : m_positionals) {
            auto const& cmd = m_cmds.at(name);
            std::cerr << " <" << name << ">\n\t" << (cmd.is_required ? "REQUIRED: " : "")
                      << cmd.descr << "\n\n";
        }
        print_named(true);
        std::cerr << " [-h,--help]\n\tPrint this help text and silently exits." << std::endl;
    }

    bool add(std::string const& name, std::string const& descr, std::string const& shorthand,
             bool is_required, bool is_boolean = false) {
        bool ret = m_cmds
                       .emplace(name, cmd{shorthand, is_boolean ? "false" : "", descr, is_required,
                                          is_boolean})
                       .second;
        if (ret) {
            if (is_required) m_required += 1;
            m_names.push_back(name);
            m_shorthands.emplace(shorthand, m_names.size() - 1);
        }
        return ret;
    }

    bool add_positional(std::string const& name, std::string const& descr, bool is_required,
                        bool variadic = false) {
        if (m_variadic) return false;
        if (m_cmds.find(name) != m_cmds.end()) return false;
        if (is_required && m_required_positionals != m_positionals.size()) return false;

        m_cmds.emplace(name, cmd{"", "", descr, is_required, false});
        m_positionals.push_back(name);
        m_variadic = variadic;
        if (is_required) m_required_positionals += 1;
        return true;
    }

    template <typename T, typename Parse = default_parse>
    T get(std::string const& name) const {
        auto it = m_cmds.find(name);
        if (it == m_cmds.end()) throw std::runtime_error("error: '" + name + "' not found");
        auto const& value = (*it).second.value;
        return Parse::template parse<T>(value);
    }

    std::vector<std::string> const& get_many(std::string const& name) const {
        if (!m_variadic || name != m_positionals.back())
            throw std::runtime_error("error: '" + name + "' is not a variadic positional");
        return m_values;
    }

    bool parsed(std::string const& name) const {
        auto it = m_cmds.find(name);
        if (it == m_cmds.end()) return false;
        auto const& cmd = (*it).second;
        if (cmd.is_boolean) {
            if (cmd.value == "true") return true;
            if (cmd.value == "false") return false;
            assert(false);  // should never happen
        }
        return cmd.value != "";
    }

    template <typename T, typename Parse = default_parse>
    T get(std::string const& name, T default_value) const {
        if (parsed(name)) return get<T, Parse>(name);
        return default_value;
    }

private:
    int m_argc;
    char** m_argv;
    int m_required;
    size_t m_required_positionals;
    std::unordered_map<std::string, cmd> m_cmds;
    std::unordered_map<std::string, int> m_shorthands;
    std::vector<std::string> m_names;
    std::vector<std::string> m_positionals;
    bool m_variadic = false;
    std::vector<std::string> m_values;

    bool abort() const {
        help();
        return false;
    }
};

}  // namespace cmd_line_parser
