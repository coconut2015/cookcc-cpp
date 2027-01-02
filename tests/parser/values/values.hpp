// What the values of symbols can be: types nested in the grammar class, references, const and static
// actions, one value for two parameters, YYValue for a symbol with several types, a token whose value
// is an int, and an action that ends the parse. values.output was checked by hand.

#include "values_parser.hpp"

#include <iostream>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

class [[cookcc::option (base = ValuesParser, output = "values_parser.hpp", start = program)]]
Values : public ValuesParser<Values>
{
public:
    enum class [[cookcc::tokens]]
    Token { NUMBER, NAME, KEY, SIZE, STOP };

    struct Pair
    {
        std::string name;
        std::unique_ptr<long> value;
    };
    using Pairs = std::vector<Pair>;
    enum class Key { First, Second };
    struct Count
    {
        int value;
    };

    [[cookcc::lex ("[0-9]+", token = NUMBER)]]
    long number () const { return std::stol (std::string (yyText ())); }

    [[cookcc::lex ("[a-z]+", token = NAME)]]
    const std::string& name ()
    {
        m_name = std::string (yyText ());
        return m_name;
    }

    [[cookcc::lex ("'#'[12]", token = KEY)]]
    Key key () { return yyText ()[1] == '1' ? Key::First : Key::Second; }

    // with token =, an int is the value of the token, not a token
    [[cookcc::lex ("'@'[0-9]+", token = SIZE)]]
    int size () { return std::stoi (std::string (yyText ().substr (1))); }

    [[cookcc::lex ("STOP", token = STOP)]]
    void stop () {}

    [[cookcc::lex ("[=;,!&]")]]
    int punctuation () { return yyText ()[0]; }

    [[cookcc::lex (R"([ \n]+)")]]
    void space () {}

    [[cookcc::lex ("<<EOF>>", token = $)]]
    void eof () {}

    [[cookcc::rule (program, "stmts STOP", args = 1, value = false)]]
    int program (Count count)
    {
        std::cout << "stopped after " << count.value << "\n";
        return -count.value;
    }

    [[cookcc::rule (stmts, "")]]
    static Count none () { return {0}; }

    [[cookcc::rule (stmts, "stmts stmt ';'", args = 1)]]
    Count more (const Count& n) const { return {n.value + 1}; }

    [[cookcc::rule (stmt, "pairs")]]
    void print (const Pairs& pairs)
    {
        for (const Pair& p : pairs)
        {
            std::cout << p.name << "=" << *p.value << " ";
        }
        std::cout << "\n";
    }

    [[cookcc::rule (pairs, "pair")]]
    Pairs first (Pair pair)
    {
        Pairs pairs;
        pairs.push_back (std::move (pair));
        return pairs;
    }

    [[cookcc::rule (pairs, "pairs ',' pair", args = (1, 3))]]
    Pairs next (Pairs&& pairs, Pair&& pair)
    {
        pairs.push_back (std::move (pair));
        return std::move (pairs);
    }

    [[cookcc::rule (pair, "NAME '=' NUMBER", args = (1, 3))]]
    Pair pair (std::string name, const long value)
    {
        return {std::move (name), std::make_unique<long> (value)};
    }

    // the value goes to both parameters
    [[cookcc::rule (stmt, "'!' NAME", args = (2, 2))]]
    void twice (std::string a, std::string b) { std::cout << a << a.size () << b << b.size () << "\n"; }

    [[cookcc::rule (stmt, "SIZE")]]
    void sized (int n) { std::cout << "size " << n << "\n"; }

    // item has three types and no value, so the action takes any
    [[cookcc::rule (stmt, "'&' item", args = 2)]]
    void show (YYValue item)
    {
        std::visit (
            [] (const auto& v)
            {
                using T = std::decay_t<decltype (v)>;
                if constexpr (std::is_same_v<T, long>)
                {
                    std::cout << "number " << v << "\n";
                }
                else if constexpr (std::is_same_v<T, std::string>)
                {
                    std::cout << "name " << v << "\n";
                }
                else if constexpr (std::is_same_v<T, Key>)
                {
                    std::cout << "key " << (v == Key::First ? 1 : 2) << "\n";
                }
                else
                {
                    std::cout << "nothing\n";
                }
            },
            item);
    }

    [[cookcc::rule (item, "NUMBER")]]
    long item (long value) { return value; }

    [[cookcc::rule (item, "NAME")]]
    std::string item (std::string value) { return value; }

    [[cookcc::rule (item, "KEY")]]
    Key item (Key value) { return value; }

    [[cookcc::rule (item, "")]]
    void item () {}

private:
    std::string m_name;
};
