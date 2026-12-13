#include <scc/isa/parser.hpp>

#include <toolkit/string.hxx>

#include <istream>
#include <args/args.hxx>
#include <scc/target.hpp>

scc::isa::Parser::Parser(std::istream &stream)
    : m_Stream(stream),
      m_Buffer(stream.get())
{
    if (auto res = ParseToken(false) >> m_Token; !res)
        throw std::runtime_error(res.error());
}

static bool is_digit(const int base, const int c)
{
    switch (base)
    {
    case 2:
        return '0' <= c && c <= '1';
    case 8:
        return '0' <= c && c <= '7';
    case 10:
        return '0' <= c && c <= '9';
    case 16:
        return ('0' <= c && c <= '9') || ('A' <= c && c <= 'F') || ('a' <= c && c <= 'f');
    default:
        return false;
    }
}

toolkit::result<scc::isa::Token> scc::isa::Parser::ParseToken(const bool eol)
{
    enum class State
    {
        None,
        EndOfLine,
        Identifier,
        Constant,
    } state = State::None;

    std::string value;
    int base = 10;

    auto skip = [this]
    {
        m_Buffer = m_Stream.get();
    };

    auto push = [this, &value]
    {
        value += static_cast<char>(m_Buffer);
        m_Buffer = m_Stream.get();
    };

    while (m_Buffer >= 0)
    {
        switch (state)
        {
        case State::None:
            switch (m_Buffer)
            {
            case '\r':
            case '\n':
            case ';':
                skip();
                if (eol)
                    state = State::EndOfLine;
                break;
            case '0':
                skip();
                switch (m_Buffer)
                {
                case 'b':
                    base = 2;
                    skip();
                    state = State::Constant;
                    break;
                case 'x':
                    base = 16;
                    skip();
                    state = State::Constant;
                    break;
                default:
                    base = 8;
                    value = "0";
                    state = State::Constant;
                    break;
                }
                break;
            default:
                if (is_digit(10, m_Buffer))
                {
                    base = 10;
                    state = State::Constant;
                    break;
                }

                if (m_Buffer == '_' || std::isalpha(m_Buffer))
                {
                    state = State::Identifier;
                    break;
                }

                push();
                return Token{ .Type = TokenType::Other, .Value = std::move(value) };
            }
            break;

        case State::EndOfLine:
            switch (m_Buffer)
            {
            case '\r':
            case '\n':
            case ';':
                skip();
                break;
            default:
                return Token{ .Type = TokenType::EndOfLine };
            }

        case State::Identifier:
            if (m_Buffer == '_' || std::isalnum(m_Buffer))
            {
                push();
                break;
            }
            return Token{ .Type = TokenType::Identifier, .Value = std::move(value) };

        case State::Constant:
            if (is_digit(base, m_Buffer))
            {
                push();
                break;
            }
            {
                std::uint64_t constant;
                if (auto res = toolkit::parse_string<std::uint64_t>(value, base) >> constant; !res)
                    return res;
                return Token{ .Type = TokenType::Constant, .Constant = constant };
            }
        }
    }

    return Token{ .Type = TokenType::EndOfFile };
}

toolkit::result<scc::isa::Token> scc::isa::Parser::Skip()
{
    auto token = std::move(m_Token);
    if (auto res = ParseToken(m_Eol) >> m_Token; !res)
        return res;
    return token;
}

bool scc::isa::Parser::At(const TokenType type) const
{
    return m_Token.Type == type;
}

bool scc::isa::Parser::At(const TokenType type, const std::string &value) const
{
    return m_Token.Type == type && m_Token.Value == value;
}

toolkit::result<scc::isa::Token> scc::isa::Parser::Expect(TokenType type)
{
    if (m_Token.Type == type)
        return Skip();
    return toolkit::make_error(
        "expected type '{}', actually type '{}'",
        type,
        m_Token.Type);
}

toolkit::result<> scc::isa::Parser::Expect(TokenType type, const std::string &value)
{
    if (m_Token.Type == type && m_Token.Value == value)
        return Skip();
    return toolkit::make_error(
        "expected type '{}' value '{}', actually type '{}' value '{}'",
        type,
        value,
        m_Token.Type,
        m_Token.Value);
}

toolkit::result<> scc::isa::Parser::ParseForm()
{
    m_Values.clear();
    m_Conditions.clear();

    std::string name;
    if (auto res = Expect(TokenType::Identifier).extract(&Token::Value) >> name; !res)
        return res;

    std::vector<platform::OperandConstraint> constraints;
    if (At(TokenType::Other, "["))
    {
        if (auto res = Skip(); !res)
            return res;

        while (!At(TokenType::Other, "]"))
        {
            platform::OperandConstraint constraint;
            if (auto res = ParseConstraint() >> constraint; !res)
                return res;

            constraints.push_back(constraint);

            if (!At(TokenType::Other, "]"))
                if (auto res = Expect(TokenType::Other, ","); !res)
                    return res;
        }

        if (auto res = Expect(TokenType::Other, "]"); !res)
            return res;
    }

    if (auto res = Expect(TokenType::Other, "="); !res)
        return res;

    encode::EncodingNode node;
    if (auto res = ParseNode() >> node; !res)
        return res;

    (void) name;
    (void) constraints;
    (void) node;

    return {};
}

toolkit::result<scc::isa::Macro> scc::isa::Parser::ParseMacro()
{
    m_Values.clear();
    m_Conditions.clear();

    if (auto res = Expect(TokenType::Other, "@"); !res)
        return res;

    std::string name;
    if (auto res = Expect(TokenType::Identifier).extract(&Token::Value) >> name; !res)
        return res;

    std::vector<std::string> arguments;
    if (At(TokenType::Other, "("))
    {
        if (auto res = Skip(); !res)
            return res;

        while (!At(TokenType::Other, ")"))
        {
            std::string argument;
            if (auto res = Expect(TokenType::Identifier).extract(&Token::Value) >> argument; !res)
                return res;

            arguments.push_back(std::move(argument));

            if (!At(TokenType::Other, ")"))
                if (auto res = Expect(TokenType::Other, ","); !res)
                    return res;
        }

        if (auto res = Expect(TokenType::Other, ")"); !res)
            return res;
    }

    if (auto res = Expect(TokenType::Other, "="); !res)
        return res;

    encode::EncodingNode node;
    if (auto res = ParseNode() >> node; !res)
        return res;

    return Macro
    {
        .Name      = std::move(name),
        .Arguments = std::move(arguments),
        .Node      = std::move(node),
    };
}

toolkit::result<scc::encode::EncodingNode> scc::isa::Parser::ParseNode()
{
    if (At(TokenType::Other, "{"))
        return ParseSequence();
    if (At(TokenType::Identifier, "choice"))
        return ParseChoice();
    if (At(TokenType::Identifier, "emit"))
        return ParseEmit();

    if (At(TokenType::Other, "@"))
        return ParseMacroCall();

    if (At(TokenType::Identifier))
        return ParseDefinition();

    return toolkit::make_error(
        "undefined node starting with type '{}' value '{}'",
        m_Token.Type,
        m_Token.Value);
}

toolkit::result<scc::encode::EncodingNode> scc::isa::Parser::ParseSequence()
{
    if (auto res = Expect(TokenType::Other, "{"); !res)
        return res;

    std::vector<encode::EncodingNode> nodes;

    while (!At(TokenType::Other, "}"))
    {
        encode::EncodingNode node;
        if (auto res = ParseNode() >> node; !res)
            return res;

        nodes.push_back(std::move(node));
    }

    if (auto res = Expect(TokenType::Other, "}"); !res)
        return res;

    return encode::EncodingNode
    {
        .Data = encode::EncodingSequence
        {
            .Nodes = std::move(nodes),
        },
    };
}

toolkit::result<scc::encode::EncodingNode> scc::isa::Parser::ParseChoice()
{
    if (auto res = Expect(TokenType::Identifier, "choice"); !res)
        return res;

    if (auto res = Expect(TokenType::Other, "{"); !res)
        return res;

    std::vector<encode::EncodingChoice::Alternative> alternatives;

    while (!At(TokenType::Other, "}"))
    {
        encode::ConditionExpression condition;
        if (auto res = ParseCondition() >> condition; !res)
            return res;

        if (auto res = Expect(TokenType::Other, "-"); !res)
            return res;
        if (auto res = Expect(TokenType::Other, ">"); !res)
            return res;

        encode::EncodingNode node;
        if (auto res = ParseNode() >> node; !res)
            return res;

        alternatives.push_back(
            {
                .Condition = std::move(condition),
                .Nodes     = { std::move(node) },
            }
        );
    }

    if (auto res = Expect(TokenType::Other, "}"); !res)
        return res;

    return encode::EncodingNode
    {
        .Data = encode::EncodingChoice
        {
            .Alternatives = std::move(alternatives),
        },
    };
}

toolkit::result<scc::encode::EncodingNode> scc::isa::Parser::ParseEmit()
{
    if (auto res = Expect(TokenType::Identifier, "emit"); !res)
        return res;

    if (auto res = Expect(TokenType::Other, "("); !res)
        return res;

    std::uint64_t bit_width;
    if (auto res = Expect(TokenType::Constant).extract(&Token::Constant) >> bit_width; !res)
        return res;

    if (auto res = Expect(TokenType::Other, ","); !res)
        return res;

    encode::ValueExpression value;
    if (auto res = ParseValue(); !res)
        return res;

    std::vector<encode::BitMapping> mappings;
    if (At(TokenType::Other, ","))
    {
        if (auto res = Skip(); !res)
            return res;

        return toolkit::make_error("TODO");
    }

    if (auto res = Expect(TokenType::Other, ")"); !res)
        return res;

    return encode::EncodingNode
    {
        .Data = encode::EncodingEmit
        {
            .BitWidth = static_cast<std::uint32_t>(bit_width),
            .Value    = std::move(value),
            .Mappings = std::move(mappings),
        },
    };
}

toolkit::result<scc::encode::EncodingNode> scc::isa::Parser::ParseMacroCall()
{
    if (auto res = Expect(TokenType::Other, "@"); !res)
        return res;

    std::string callee;
    if (auto res = Expect(TokenType::Identifier).extract(&Token::Value) >> callee; !res)
        return res;

    if (auto res = Expect(TokenType::Other, "("); !res)
        return res;

    std::vector<encode::ValueExpression> arguments;
    while (!At(TokenType::Other, ")"))
    {
        encode::ValueExpression argument;
        if (auto res = ParseValue() >> argument; !res)
            return res;

        arguments.push_back(std::move(argument));

        if (!At(TokenType::Other, ")"))
            if (auto res = Expect(TokenType::Other, ","); !res)
                return res;
    }

    if (auto res = Expect(TokenType::Other, ")"); !res)
        return res;

    const auto it = m_Macros.find(callee);
    if (it == m_Macros.end())
        return toolkit::make_error("undefined macro '{}'", callee);

    const auto &macro = it->second;

    if (macro.Arguments.size() != arguments.size())
        return toolkit::make_error("invalid macro call arguments");

    return macro.Node;
}

toolkit::result<scc::encode::EncodingNode> scc::isa::Parser::ParseDefinition()
{
}

toolkit::result<scc::encode::ValueExpression> scc::isa::Parser::ParseValue()
{
    if (At(TokenType::Constant))
        return ParseValueConstant();

    if (At(TokenType::Other, "%"))
        return ParseValueOperand();

    if (At(TokenType::Identifier, "sext"))
        return ParseValueSignExtend();
    if (At(TokenType::Identifier, "zext"))
        return ParseValueZeroExtend();
    if (At(TokenType::Identifier, "trunc"))
        return ParseValueTruncate();
    if (At(TokenType::Identifier, "choice"))
        return ParseValueSelect();

    // TODO: Add
    // TODO: Subtract
    // TODO: Multiply
    // TODO: Divide
    // TODO: Remainder

    // TODO: BitwiseAnd
    // TODO: BitwiseOr
    // TODO: BitwiseXOr
    // TODO: BitwiseNot

    // TODO: ShiftLeft
    // TODO: ShiftRight

    // TODO: BitExtract '<value>[<beg>:<end>]' | '<value>[<beg = end>]'

    return toolkit::make_error(
        "undefined value starting with type '{}' value '{}'",
        m_Token.Type,
        m_Token.Value);
}

toolkit::result<scc::encode::ValueExpression> scc::isa::Parser::ParseValueConstant()
{
    std::uint64_t constant;
    if (auto res = Expect(TokenType::Constant).extract(&Token::Constant) >> constant; !res)
        return res;

    return encode::ValueExpression
    {
        .Kind     = encode::ValueKind::Constant,
        .Constant = constant,
    };
}

toolkit::result<scc::encode::ValueExpression> scc::isa::Parser::ParseValueOperand()
{
    if (auto res = Expect(TokenType::Other, "%"); !res)
        return res;

    std::uint64_t operand_index;
    if (auto res = Expect(TokenType::Constant).extract(&Token::Constant) >> operand_index; !res)
        return res;

    if (At(TokenType::Other, ":"))
        return ParseValueProperty(operand_index);

    return encode::ValueExpression
    {
        .Kind         = encode::ValueKind::Operand,
        .OperandIndex = static_cast<std::uint32_t>(operand_index),
    };
}

toolkit::result<scc::encode::ValueExpression> scc::isa::Parser::ParseValueProperty(std::uint64_t operand_index)
{
    // TODO: lookup property id for given property name for the target platform
    static const std::unordered_map<std::string, std::uint32_t> map
    {
        { "base?", static_cast<std::uint32_t>(encode::OperandProperty::HasBaseRegister) },
        { "index?", static_cast<std::uint32_t>(encode::OperandProperty::HasIndexRegister) },
        { "base", static_cast<std::uint32_t>(encode::OperandProperty::BaseRegister) },
        { "index", static_cast<std::uint32_t>(encode::OperandProperty::IndexRegister) },
        { "scale", static_cast<std::uint32_t>(encode::OperandProperty::Scale) },
        { "displacement", static_cast<std::uint32_t>(encode::OperandProperty::Displacement) },
    };

    if (auto res = Expect(TokenType::Other, ":"); !res)
        return res;

    std::string property_name;
    if (auto res = Expect(TokenType::Identifier).extract(&Token::Value) >> property_name; !res)
        return res;

    if (At(TokenType::Other, "?"))
    {
        if (auto res = Skip(); !res)
            return res;

        property_name += '?';
    }

    const auto it = map.find(property_name);
    if (it == map.end())
        return toolkit::make_error("undefined property name '{}'", property_name);

    return encode::ValueExpression
    {
        .Kind         = encode::ValueKind::Property,
        .OperandIndex = static_cast<std::uint32_t>(operand_index),
        .PropertyId   = it->second,
    };
}

toolkit::result<scc::encode::ValueExpression> scc::isa::Parser::ParseValueSignExtend()
{
    if (auto res = Expect(TokenType::Identifier, "sext"); !res)
        return res;

    if (auto res = Expect(TokenType::Other, "("); !res)
        return res;

    encode::ValueExpression value;
    if (auto res = ParseValue() >> value; !res)
        return res;

    if (auto res = Expect(TokenType::Other, ")"); !res)
        return res;

    return encode::ValueExpression
    {
        .Kind   = encode::ValueKind::SignExtend,
        .Values = { std::move(value) },
    };
}

toolkit::result<scc::encode::ValueExpression> scc::isa::Parser::ParseValueZeroExtend()
{
    if (auto res = Expect(TokenType::Identifier, "zext"); !res)
        return res;

    if (auto res = Expect(TokenType::Other, "("); !res)
        return res;

    encode::ValueExpression value;
    if (auto res = ParseValue() >> value; !res)
        return res;

    if (auto res = Expect(TokenType::Other, ")"); !res)
        return res;

    return encode::ValueExpression
    {
        .Kind   = encode::ValueKind::ZeroExtend,
        .Values = { std::move(value) },
    };
}

toolkit::result<scc::encode::ValueExpression> scc::isa::Parser::ParseValueTruncate()
{
    if (auto res = Expect(TokenType::Identifier, "trunc"); !res)
        return res;

    if (auto res = Expect(TokenType::Other, "("); !res)
        return res;

    encode::ValueExpression value;
    if (auto res = ParseValue() >> value; !res)
        return res;

    if (auto res = Expect(TokenType::Other, ")"); !res)
        return res;

    return encode::ValueExpression
    {
        .Kind   = encode::ValueKind::Truncate,
        .Values = { std::move(value) },
    };
}

toolkit::result<scc::encode::ValueExpression> scc::isa::Parser::ParseValueSelect()
{
    if (auto res = Expect(TokenType::Identifier, "choice"); !res)
        return res;

    if (auto res = Expect(TokenType::Other, "{"); !res)
        return res;

    std::vector<encode::ConditionExpression> conditions;
    std::vector<encode::ValueExpression> values;

    while (!At(TokenType::Other, "}"))
    {
        encode::ConditionExpression condition;
        if (auto res = ParseCondition() >> condition; !res)
            return res;

        if (auto res = Expect(TokenType::Other, "-"); !res)
            return res;
        if (auto res = Expect(TokenType::Other, ">"); !res)
            return res;

        encode::ValueExpression value;
        if (auto res = ParseValue() >> value; !res)
            return res;

        conditions.push_back(std::move(condition));
        values.push_back(std::move(value));
    }

    if (auto res = Expect(TokenType::Other, "}"); !res)
        return res;

    return encode::ValueExpression
    {
        .Kind       = encode::ValueKind::Select,
        .Values     = std::move(values),
        .Conditions = std::move(conditions),
    };
}

toolkit::result<scc::encode::ConditionExpression> scc::isa::Parser::ParseCondition()
{
    if (At(TokenType::Identifier, "always"))
    {
        if (auto res = Skip(); !res)
            return res;
        return encode::ConditionExpression
        {
            .Kind = encode::ConditionKind::Always,
        };
    }

    if (At(TokenType::Identifier, "never"))
    {
        if (auto res = Skip(); !res)
            return res;
        return encode::ConditionExpression
        {
            .Kind = encode::ConditionKind::Never,
        };
    }

    if (At(TokenType::Identifier, "is_signed"))
    {
        if (auto res = Skip(); !res)
            return res;

        if (auto res = Expect(TokenType::Other, "("); !res)
            return res;

        encode::ValueExpression value;
        if (auto res = ParseValue() >> value; !res)
            return res;

        if (auto res = Expect(TokenType::Other, ")"); !res)
            return res;

        return encode::ConditionExpression
        {
            .Kind   = encode::ConditionKind::IsSigned,
            .Values = { std::move(value) },
        };
    }

    if (At(TokenType::Identifier, "is_aligned"))
    {
        if (auto res = Skip(); !res)
            return res;

        if (auto res = Expect(TokenType::Other, "("); !res)
            return res;

        encode::ValueExpression value;
        if (auto res = ParseValue() >> value; !res)
            return res;

        if (auto res = Expect(TokenType::Other, ")"); !res)
            return res;

        return encode::ConditionExpression
        {
            .Kind   = encode::ConditionKind::IsAligned,
            .Values = { std::move(value) },
        };
    }

    if (At(TokenType::Identifier, "fits_unsigned"))
    {
        if (auto res = Skip(); !res)
            return res;

        if (auto res = Expect(TokenType::Other, "("); !res)
            return res;

        std::uint64_t bit_width;
        if (auto res = Expect(TokenType::Constant).extract(&Token::Constant) >> bit_width; !res)
            return res;

        if (auto res = Expect(TokenType::Other, ","); !res)
            return res;

        encode::ValueExpression value;
        if (auto res = ParseValue() >> value; !res)
            return res;

        if (auto res = Expect(TokenType::Other, ")"); !res)
            return res;

        return encode::ConditionExpression
        {
            .Kind     = encode::ConditionKind::FitsUnsigned,
            .BitWidth = static_cast<std::uint32_t>(bit_width),
            .Values   = { std::move(value) },
        };
    }

    if (At(TokenType::Identifier, "fits_signed"))
    {
        if (auto res = Skip(); !res)
            return res;

        if (auto res = Expect(TokenType::Other, "("); !res)
            return res;

        std::uint64_t bit_width;
        if (auto res = Expect(TokenType::Constant).extract(&Token::Constant) >> bit_width; !res)
            return res;

        if (auto res = Expect(TokenType::Other, ","); !res)
            return res;

        encode::ValueExpression value;
        if (auto res = ParseValue() >> value; !res)
            return res;

        if (auto res = Expect(TokenType::Other, ")"); !res)
            return res;

        return encode::ConditionExpression
        {
            .Kind     = encode::ConditionKind::FitsSigned,
            .BitWidth = static_cast<std::uint32_t>(bit_width),
            .Values   = { std::move(value) },
        };
    }

    // TODO: Equal
    // TODO: NotEqual
    // TODO: LessThan
    // TODO: LessEqual
    // TODO: GreaterThan
    // TODO: GreaterEqual

    // TODO: And
    // TODO: Or
    // TODO: Not

    return toolkit::make_error(
        "undefined condition starting with type '{}' value '{}'",
        m_Token.Type,
        m_Token.Value);
}

toolkit::result<scc::platform::OperandConstraint> scc::isa::Parser::ParseConstraint()
{
    platform::OperandKind kind;
    if (auto res = ParseConstraintKind() >> kind; !res)
        return res;

    if (auto res = Expect(TokenType::Other, "<"); !res)
        return res;

    std::uint64_t bit_width;
    if (auto res = Expect(TokenType::Constant).extract(&Token::Constant) >> bit_width; !res)
        return res;

    if (auto res = Expect(TokenType::Other, ">"); !res)
        return res;

    return platform::OperandConstraint
    {
        .Kind     = kind,
        .BitWidth = static_cast<std::uint8_t>(bit_width),
    };
}

toolkit::result<scc::platform::OperandKind> scc::isa::Parser::ParseConstraintKind()
{
    static const std::unordered_map<std::string, platform::OperandKind> map
    {
        { "imm", platform::OperandKind::Immediate },
        { "reg", platform::OperandKind::Register },
        { "mem", platform::OperandKind::Memory },
    };

    std::string str;
    if (auto res = Expect(TokenType::Identifier).extract(&Token::Value) >> str; !res)
        return res;

    if (const auto it = map.find(str); it != map.end())
        return it->second;

    return toolkit::make_error("undefined constraint kind '{}'", str);
}
