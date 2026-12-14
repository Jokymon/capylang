#include "lexer.hpp"
#include "tools.hpp"
#include <charconv>
#include <system_error>

const uint32_t MAX_ONE_B = 0x80;
const uint32_t MAX_TWO_B = 0x800;
const uint32_t MAX_THREE_B = 0x10000;
const int TAG_CONT = 0x80;
const int TAG_TWO_B = 0xc0;
const int TAG_THREE_B = 0xe0;
const int TAG_FOUR_B = 0xf0;

size_t len_utf8(uint32_t code)
{
    if (code < MAX_ONE_B)
        return 1;
    else if (code < MAX_TWO_B)
        return 2;
    else if (code < MAX_THREE_B)
        return 3;
    return 4;
}

void encode_utf8_raw_unchecked(uint32_t code, std::string& dst)
{
    auto len = len_utf8(code);
    if (len == 1)
    {
        dst += code;
        return;
    }

    int last1 = (code >> 0 & 0x3f) | TAG_CONT & 0xff;
    int last2 = (code >> 6 & 0x3f) | TAG_CONT & 0xff;
    int last3 = (code >> 12 & 0x3f) | TAG_CONT & 0xff;
    int last4 = (code >> 18 & 0x3f) | TAG_FOUR_B & 0xff;

    if (len == 2)
    {
        dst += (last2 | TAG_TWO_B);
        dst += last1;
        return;
    }

    if (len == 3)
    {
        dst += (last3 | TAG_THREE_B);
        dst += last2;
        dst += last1;
        return;
    }

    dst += last4;
    dst += last3;
    dst += last2;
    dst += last1;
}

bool is_digit_of_base(int ch, int base)
{
    if (base == 10)
        return std::isdigit(ch);
    else
        return std::isxdigit(ch);
}

std::string token_symbol::to_string() const
{
    switch (sym_type)
    {
        case sym_kw_allocate:
            return "allocate";
        case sym_kw_as:
            return "as";
        case sym_kw_break:
            return "break";
        case sym_kw_else:
            return "else";
        case sym_kw_fn:
            return "fn";
        case sym_kw_global:
            return "global";
        case sym_kw_if:
            return "if";
        case sym_kw_import:
            return "import";
        case sym_kw_include:
            return "include";
        case sym_kw_let:
            return "let";
        case sym_kw_mut:
            return "mut";
        case sym_kw_record:
            return "record";
        case sym_kw_return:
            return "return";
        case sym_kw_while:
            return "while";
        case sym_arrow:
            return "->";
        case sym_at:
            return "@";
        case sym_bar:
            return "|";
        case sym_barbar:
            return "||";
        case sym_colon:
            return ":";
        case sym_comma:
            return ",";
        case sym_dcolon:
            return "::";
        case sym_dquote:
            return "\"";
        case sym_eqeq:
            return "==";
        case sym_equal:
            return "=";
        case sym_et:
            return "&";
        case sym_etet:
            return "&&";
        case sym_lt:
            return "<";
        case sym_lte:
            return "<=";
        case sym_ltlt:
            return "<<";
        case sym_gt:
            return ">";
        case sym_gte:
            return ">=";
        case sym_gtgt:
            return ">>";
        case sym_noteq:
            return "!=";
        case sym_minus:
            return "-";
        case sym_percent:
            return "%";
        case sym_period:
            return ".";
        case sym_plus:
            return "+";
        case sym_semicolon:
            return ";";
        case sym_slash:
            return "/";
        case sym_star:
            return "*";
        case sym_paren_open:
            return "(";
        case sym_paren_close:
            return ")";
        case sym_curly_open:
            return "{";
        case sym_curly_close:
            return "}";
        case sym_square_open:
            return "[";
        case sym_square_close:
            return "]";
    }
}

int get_precedence(operator_type op_type)
{
    switch (op_type)
    {
        case op_conversion:
            return 10;
        // unary minus precedence according to
        // PRECEDENCE_UNARY_MINUS
        case op_multiply:
        case op_division:
        case op_modulus:
            return 8;
        case op_minus:
        case op_plus:
            return 7;
        case op_shl:
        case op_shr:
            return 6;
        case op_and_arith:
            return 5;
        case op_or_arith:
            return 4;
        case op_equals:
        case op_notequals:
        case op_lessthan:
        case op_lessthan_equal:
        case op_greaterthan:
        case op_greaterthan_equal:
            return 3;
        case op_and:
        case op_or:
            return 2;
        case op_assignment:
            return 1;
        default:
            return 0;
    }
}

operator_type op_from_symbol(const token_symbol& symbol)
{
    switch (symbol.sym_type)
    {
        case token_symbol::sym_minus:
            return op_minus;
        case token_symbol::sym_plus:
            return op_plus;
        case token_symbol::sym_star:
            return op_multiply;
        case token_symbol::sym_slash:
            return op_division;
        case token_symbol::sym_percent:
            return op_modulus;
        case token_symbol::sym_equal:
            return op_assignment;
        case token_symbol::sym_eqeq:
            return op_equals;
        case token_symbol::sym_noteq:
            return op_notequals;
        case token_symbol::sym_lt:
            return op_lessthan;
        case token_symbol::sym_lte:
            return op_lessthan_equal;
        case token_symbol::sym_ltlt:
            return op_shl;
        case token_symbol::sym_gt:
            return op_greaterthan;
        case token_symbol::sym_gtgt:
            return op_shr;
        case token_symbol::sym_gte:
            return op_greaterthan_equal;
        case token_symbol::sym_bar:
            return op_or_arith;
        case token_symbol::sym_barbar:
            return op_or;
        case token_symbol::sym_et:
            return op_and_arith;
        case token_symbol::sym_etet:
            return op_and;
        case token_symbol::sym_kw_as:
            return op_conversion;
        default:
            CAPY_FAIL("Unexpected operator symbol");
            return op_conversion;
    }
}

bool is_id_start_character(char ch)
{
    if (ch >= 'a' && ch <= 'z')
    {
        return true;
    }
    if (ch >= 'A' && ch <= 'Z')
    {
        return true;
    }
    if ((ch == '$') || (ch == '_'))
    {
        return true;
    }
    return false;
}

bool is_id_character(char ch)
{
    if (is_id_start_character(ch))
    {
        return true;
    }
    if (ch >= '0' && ch <= '9')
    {
        return true;
    }
    return false;
}

std::string repr_op(operator_type op)
{
    switch (op)
    {
        case op_division:
            return "/";
        case op_multiply:
            return "*";
        case op_modulus:
            return "%";
        case op_minus:
            return "-";
        case op_plus:
            return "+";
        case op_assignment:
            return "=";
        case op_equals:
            return "==";
        case op_notequals:
            return "!=";
        case op_lessthan:
            return "<";
        case op_lessthan_equal:
            return "<=";
        case op_shl:
            return "<<";
        case op_greaterthan:
            return ">";
        case op_greaterthan_equal:
            return ">=";
        case op_shr:
            return ">>";
        case op_and_arith:
            return "&";
        case op_and:
            return "&&";
        case op_or_arith:
            return "|";
        case op_or:
            return "||";
        case op_conversion:
            return "as";
    }
}

std::string repr_token(const token& tok)
{
    return std::visit([&](const auto& n) -> std::string
                      {
                          using T = std::decay_t<decltype(n)>;

                          if constexpr (std::is_same_v<T, token_eof>) {
                            return "<TOK_EOF>";
                          } else if constexpr (std::is_same_v<T, token_identifier>) {
                            return "<TOK_ID: "+n.name+">";
                          } else if constexpr (std::is_same_v<T, token_illegal>) {
                            return "<TOK_ILLEGAL: "+n.token_text+">";
                          } else if constexpr (std::is_same_v<T, token_integer>) {
                            return "<TOK_INT: "+std::to_string(n.number)+">";
                          } else if constexpr (std::is_same_v<T, token_char_literal>) {
                            return "<TOK_CHAR: "+std::to_string(n.ch)+">";
                          } else if constexpr (std::is_same_v<T, token_string_literal>) {
                            return "<TOK_STR: "+n.str+">";
                          } else if constexpr (std::is_same_v<T, token_symbol>) {
                            return "<TOK_SYM: "+n.to_string()+">";
                          } else {
                            return "<!TOK_FAIL!>";
                          } },
                      tok);
}

lexer::lexer(diagnostic_bag& diagnostics, std::istream& input, const std::string& file_path)
: diagnostic_emitter(diagnostics, diagnostic_phase::lexer)
, input_(input)
, input_file_path(file_path)
, lookahead_(std::nullopt)
, look_ahead_position{}
, current_position{}
{
    look_ahead_position.filename = file_path;
    current_position.filename = file_path;
}

const token& lexer::peek_token()
{
    if (!lookahead_)
    {
        lookahead_ = parse_token();
    }
    return *lookahead_;
}

source_position lexer::current_source_position() const
{
    return current_position;
}

bool lexer::ahead_is_sym(token_symbol::symbol_type symbol)
{
    return ahead_is<token_symbol>() && (next_as<token_symbol>().sym_type == symbol);
}

bool lexer::ahead_is_operator()
{
    const auto& tok = peek_token();
    return std::visit(
        [&](const auto& tok) -> bool
        {
            using T = std::decay_t<decltype(tok)>;

            if constexpr (std::is_same_v<T, token_symbol>)
            {
                switch (tok.sym_type)
                {
                    case token_symbol::sym_minus:
                    case token_symbol::sym_plus:
                    case token_symbol::sym_star:
                    case token_symbol::sym_slash:
                    case token_symbol::sym_percent:
                    case token_symbol::sym_equal:
                    case token_symbol::sym_eqeq:
                    case token_symbol::sym_lt:
                    case token_symbol::sym_lte:
                    case token_symbol::sym_ltlt:
                    case token_symbol::sym_gt:
                    case token_symbol::sym_gte:
                    case token_symbol::sym_gtgt:
                    case token_symbol::sym_noteq:
                    case token_symbol::sym_bar:
                    case token_symbol::sym_barbar:
                    case token_symbol::sym_et:
                    case token_symbol::sym_etet:
                    case token_symbol::sym_kw_as:
                        return true;
                    default:
                        return false;
                }
            }
            else
            {
                return false;
            }
        },
        tok
    );
}

bool lexer::expect_symbol(token_symbol::symbol_type symbol)
{
    if (!ahead_is<token_symbol>() || next_as<token_symbol>().sym_type != symbol)
    {
        return false;
    }
    next_token();
    return true;
}

token lexer::next_token()
{
    token temp;
    if (lookahead_)
    {
        temp = std::move(*lookahead_);
        lookahead_.reset();
    }
    else
    {
        temp = parse_token();
    }
    current_position = look_ahead_position;
    return temp;
}

int lexer::peek_char(std::size_t offset)
{
    if (offset == 0)
    {
        return input_.peek();
    }

    int ch = input_.get();
    if (ch == std::char_traits<char>::eof())
    {
        return ch;
    }

    int ahead = peek_char(offset - 1);
    input_.unget();
    return ahead;
}

int lexer::get_char()
{
    int ch = input_.get();
    if (ch == std::char_traits<char>::eof())
    {
        return ch;
    }

    if (ch == '\n')
    {
        look_ahead_position.line += 1;
        look_ahead_position.column = 1;
    }
    else
    {
        look_ahead_position.column += 1;
    }

    return ch;
}

void lexer::skip_whitespace()
{
    while (std::isspace(peek_char()))
    {
        get_char();
    }
}

void lexer::skip_comment()
{
    while (get_char() != '\n')
    {
        if (input_.eof())
        {
            return;
        }
    }
}

token lexer::parse_token()
{
    skip_whitespace();

    if (input_.eof())
    {
        return token_eof{look_ahead_position};
    }

    char ch = peek_char();
    while ((ch == '/') && (peek_char(1) == '/'))
    {
        skip_comment();
        skip_whitespace();

        ch = peek_char();
    }

    if (std::isdigit(ch))
    {
        return parse_number();
    }
    else if ((ch == '-') && (peek_char(1) == '>'))
    {
        auto start_position = look_ahead_position;
        get_char();
        get_char();
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_arrow};
    }
    else if ((ch == '!') && (peek_char(1) == '='))
    {
        auto start_position = look_ahead_position;
        get_char();
        get_char();
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_noteq};
    }
    else if (ch == '/')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_slash};
    }
    else if (ch == '*')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_star};
    }
    else if (ch == '%')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_percent};
    }
    else if (ch == '-')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_minus};
    }
    else if (ch == '+')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_plus};
    }
    else if (ch == '.')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_period};
    }
    else if ((ch == ':') && (peek_char(1) == ':'))
    {
        auto start_position = look_ahead_position;
        get_char();
        get_char();
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_dcolon};
    }
    else if (ch == ';')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_semicolon};
    }
    else if (ch == ':')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_colon};
    }
    else if (ch == ',')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_comma};
    }
    else if (ch == '=')
    {
        auto start_position = look_ahead_position;
        get_char();
        if (peek_char() == '=')
        {
            get_char();
            return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_eqeq};
        }
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_equal};
    }
    else if (ch == '<')
    {
        auto start_position = look_ahead_position;
        get_char();
        if (peek_char() == '=')
        {
            get_char();
            return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_lte};
        }
        else if (peek_char() == '<')
        {
            get_char();
            return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_ltlt};
        }
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_lt};
    }
    else if (ch == '>')
    {
        auto start_position = look_ahead_position;
        get_char();
        if (peek_char() == '=')
        {
            get_char();
            return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_gte};
        }
        else if (peek_char() == '>')
        {
            get_char();
            return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_gtgt};
        }
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_gt};
    }
    else if (ch == '&')
    {
        auto start_position = look_ahead_position;
        get_char();
        if (peek_char() == '&')
        {
            get_char();
            return token_symbol{start_position, look_ahead_position, token_symbol::sym_etet};
        }
        else
        {
            return token_symbol{start_position, look_ahead_position, token_symbol::sym_et};
        }
    }
    else if (ch == '|')
    {
        auto start_position = look_ahead_position;
        get_char();
        if (peek_char() == '|')
        {
            get_char();
            return token_symbol{start_position, look_ahead_position, token_symbol::sym_barbar};
        }
        else
        {
            return token_symbol{start_position, look_ahead_position, token_symbol::sym_bar};
        }
    }
    else if (ch == '@')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_at};
    }
    else if (ch == '(')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_paren_open};
    }
    else if (ch == ')')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_paren_close};
    }
    else if (ch == '{')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_curly_open};
    }
    else if (ch == '}')
    {
        get_char();
        return token_symbol{look_ahead_position, look_ahead_position, token_symbol::sym_curly_close};
    }
    else if (ch == '[')
    {
        auto start_position = look_ahead_position;
        get_char();
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_square_open};
    }
    else if (ch == ']')
    {
        auto start_position = look_ahead_position;
        get_char();
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_square_close};
    }
    else if (ch == '\'')
    {
        return parse_char_literal();
    }
    else if ((ch == 'b') && (peek_char(1) == '\"'))
    {
        return parse_blob_literal();
    }
    else if (ch == '\"')
    {
        return parse_string_literal();
    }
    else if (is_id_start_character(ch))
    {
        return parse_identifier_or_keyword();
    }

    get_char();
    return token_illegal{look_ahead_position, look_ahead_position, std::to_string(ch)};
}

token lexer::parse_number()
{
    auto start_position = look_ahead_position;
    int base = 10;
    std::string num;

    while (is_digit_of_base(peek_char(), base) || ((peek_char() == 'x')))
    {
        int digit = get_char();
        if (digit == 'x')
        {
            base = 16;
        }
        else
        {
            num += digit;
        }
    }

    std::string suffix;
    // we've already eating up all the digits, so if the following character
    // is something of an id (and not a whitespace or something else) then
    // this could be a type suffix
    while (is_id_character(peek_char()))
    {
        suffix += get_char();
    }

    // The literal is read as unsigned 64-bit magnitude. Whether it fits into
    // the actual type of the literal is checked later in the semantic analysis.
    std::uint64_t number = 0;
    auto [ptr, ec] = std::from_chars(num.data(), num.data() + num.size(), number, base);
    if (ec == std::errc::result_out_of_range)
    {
        std::string literal_text = (base == 16) ? ("0x" + num) : num;
        append_error_at(
            start_position,
            "Numeric literal '" + literal_text + "' exceeds the maximum value of 64-bit integers"
        );
        number = 0;
    }

    return token_integer{
        start_position, look_ahead_position, number, suffix
    };
}

token lexer::parse_identifier_or_keyword()
{
    auto start_position = look_ahead_position;
    std::string id_name;
    while (is_id_character(peek_char()))
    {
        id_name += get_char();
    }

    if (id_name == "break")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_break};
    }
    else if (id_name == "else")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_else};
    }
    else if (id_name == "fn")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_fn};
    }
    else if (id_name == "global")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_global};
    }
    else if (id_name == "if")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_if};
    }
    else if (id_name == "import")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_import};
    }
    else if (id_name == "include")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_include};
    }
    else if (id_name == "let")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_let};
    }
    else if (id_name == "mut")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_mut};
    }
    else if (id_name == "record")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_record};
    }
    else if (id_name == "return")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_return};
    }
    else if (id_name == "allocate")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_allocate};
    }
    else if (id_name == "as")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_as};
    }
    else if (id_name == "while")
    {
        return token_symbol{start_position, look_ahead_position, token_symbol::sym_kw_while};
    }
    else
    {
        return token_identifier{start_position, look_ahead_position, id_name};
    }
}

token lexer::parse_char_literal()
{
    auto start_position = look_ahead_position;
    get_char(); // parse over the opening '
    auto ch = get_char();
    if (ch == std::char_traits<char>::eof())
    {
        append_error_at(start_position, "Unterminated character literal");
        return token_illegal{start_position, look_ahead_position, "unterminated character literal"};
    }
    if (ch == '\\')
    {
        // handle escape sequences
        int next_ch = get_char();
        switch (next_ch)
        {
            case 'n':
                ch = '\n';
                break;
            case 't':
                ch = '\t';
                break;
            case '0':
                ch = 0;
                break;
            case '\\':
                ch = '\\';
                break;
            case '\"':
                ch = '\"';
                break;
            case 'u':
                ch = parse_unicode_escape();
                break;
            default:
                // TODO: handle unknown escape sequence with a warning
                ch = next_ch;
                break;
        }
    }
    if (peek_char() == std::char_traits<char>::eof())
    {
        append_error_at(start_position, "Unterminated character literal");
        return token_illegal{start_position, look_ahead_position, "unterminated character literal"};
    }
    get_char(); // parse over the closing '

    return token_char_literal{start_position, look_ahead_position, static_cast<uint32_t>(ch)};
}

token lexer::parse_string_literal()
{
    auto start_position = look_ahead_position;
    get_char(); // parse over the opening "
    std::string string_literal;

    while ((peek_char() != '\"') && (peek_char() != std::char_traits<char>::eof()))
    {
        auto current_char_pos = look_ahead_position;

        auto ch = get_char();

        if (ch == '\\')
        {
            // handle escape sequences
            char next_ch = get_char();
            switch (next_ch)
            {
                case 'n':
                    string_literal += '\n';
                    break;
                case 't':
                    string_literal += '\t';
                    break;
                case '0':
                    string_literal += '\0';
                    break;
                case '\\':
                    string_literal += '\\';
                    break;
                case '\"':
                    string_literal += '\"';
                    break;
                case 'u':
                {
                    uint32_t char_code = parse_unicode_escape();
                    encode_utf8_raw_unchecked(char_code, string_literal);
                    break;
                }
                default:
                    // TODO: add a warning text for unknown escape sequence
                    // unknown escape sequence, just add both characters as-is
                    string_literal += ch;
                    string_literal += next_ch;
                    break;
            }
        }
        else
        {
            string_literal += ch;
        }
    }
    if (peek_char() == std::char_traits<char>::eof())
    {
        append_error_at(start_position, "Unterminated string literal");
        return token_illegal{start_position, look_ahead_position, "unterminated string literal"};
    }
    get_char(); // parse over the closing "

    return token_string_literal{start_position, look_ahead_position, string_literal};
}

token lexer::parse_blob_literal()
{
    auto start_position = look_ahead_position;
    get_char(); // parse over the opening b
    get_char(); // parse over the opening "
    std::string string_literal;

    while ((peek_char() != '\"') && (peek_char() != std::char_traits<char>::eof()))
    {
        auto current_char_pos = look_ahead_position;

        auto ch = get_char();

        if (ch == '\\')
        {
            // handle escape sequences
            char next_ch = get_char();
            switch (next_ch)
            {
                case 'n':
                    string_literal += '\n';
                    break;
                case 't':
                    string_literal += '\t';
                    break;
                case '\\':
                    string_literal += '\\';
                    break;
                case '\"':
                    string_literal += '\"';
                    break;
                case 'x':
                {
                    string_literal += parse_hex_escape();
                    break;
                }
                default:
                    // TODO: add a warning text for unknown escape sequence
                    // unknown escape sequence, just add both characters as-is
                    string_literal += ch;
                    string_literal += next_ch;
                    break;
            }
        }
        else
        {
            string_literal += ch;
        }
    }
    if (peek_char() == std::char_traits<char>::eof())
    {
        append_error_at(start_position, "Unterminated blob literal");
        return token_illegal{start_position, look_ahead_position, "unterminated blob literal"};
    }
    get_char(); // parse over the closing "

    return token_string_literal{start_position, look_ahead_position, string_literal};
}

uint32_t lexer::parse_unicode_escape()
{
    auto current_char_pos = look_ahead_position;
    uint32_t char_code = 0;
    int digit = get_char(); // check for opening '{'

    if (digit == '{')
    {
        digit = get_char();
    }
    else
    {
        append_error_at(current_char_pos, "Unicode escape sequence must start with '\\u{'");
    }

    while ((digit != '}') && (digit != std::char_traits<char>::eof()))
    {
        if ((digit >= '0') && (digit <= '9'))
        {
            char_code = (char_code * 0x10) + (digit - '0');
        }
        else if ((digit >= 'a') && (digit <= 'f'))
        {
            char_code = (char_code * 0x10) + (digit - 'a' + 10);
        }
        // TODO: handle invalid digit
        digit = get_char();
    }
    if (digit == std::char_traits<char>::eof())
    {
        append_error_at(current_char_pos, "Unterminated Unicode escape sequence");
    }

    return char_code;
}

uint32_t lexer::parse_hex_escape()
{
    auto current_char_pos = look_ahead_position;
    uint32_t char_code = 0;

    // always expecting exactly two hexadecimal digits for \x sequences
    for (size_t i = 0; i < 2; i++)
    {
        int digit = get_char();

        if ((digit >= '0') && (digit <= '9'))
        {
            char_code = (char_code * 0x10) + (digit - '0');
        }
        else if ((digit >= 'a') && (digit <= 'f'))
        {
            char_code = (char_code * 0x10) + (digit - 'a' + 10);
        }
        else
        {
            append_error_at(current_char_pos, "Invalid hexadecimal digit ; must be 0-9 or a-f");
        }
    }

    return char_code;
}
