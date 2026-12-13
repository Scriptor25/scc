#pragma once

#include <scc/encoding.hpp>
#include <scc/target.hpp>

#include <toolkit/result.hxx>

#include <cstdint>
#include <iosfwd>
#include <string>

namespace scc::isa
{
    enum class TokenType
    {
        EndOfFile,
        EndOfLine,
        Identifier,
        Constant,
        Other,
    };

    struct Token
    {
        TokenType Type;
        std::string Value;
        std::uint64_t Constant{};
        std::uint64_t Operand{};
    };

    struct Macro
    {
        std::string Name;
        std::vector<std::string> Arguments;
        encode::EncodingNode Node;
    };

    class Parser
    {
    public:
        explicit Parser(std::istream &stream);

        toolkit::result<Token> ParseToken(bool eol);
        toolkit::result<Token> Skip();

        [[nodiscard]] bool At(TokenType type) const;
        [[nodiscard]] bool At(TokenType type, const std::string &value) const;

        toolkit::result<Token> Expect(TokenType type);
        toolkit::result<> Expect(TokenType type, const std::string &value);

        toolkit::result<> ParseForm();

        toolkit::result<Macro> ParseMacro();

        toolkit::result<encode::EncodingNode> ParseNode();
        toolkit::result<encode::EncodingNode> ParseSequence();
        toolkit::result<encode::EncodingNode> ParseChoice();
        toolkit::result<encode::EncodingNode> ParseEmit();
        toolkit::result<encode::EncodingNode> ParseMacroCall();
        toolkit::result<encode::EncodingNode> ParseDefinition();

        toolkit::result<encode::ValueExpression> ParseValue();
        toolkit::result<encode::ValueExpression> ParseValueConstant();
        toolkit::result<encode::ValueExpression> ParseValueOperand();
        toolkit::result<encode::ValueExpression> ParseValueProperty(std::uint64_t operand_index);
        toolkit::result<encode::ValueExpression> ParseValueSignExtend();
        toolkit::result<encode::ValueExpression> ParseValueZeroExtend();
        toolkit::result<encode::ValueExpression> ParseValueTruncate();
        toolkit::result<encode::ValueExpression> ParseValueSelect();
        toolkit::result<encode::ConditionExpression> ParseCondition();

        toolkit::result<platform::OperandConstraint> ParseConstraint();
        toolkit::result<platform::OperandKind> ParseConstraintKind();

    private:
        std::istream &m_Stream;

        int m_Buffer;
        Token m_Token;

        bool m_Eol{};

        std::unordered_map<std::string, Macro> m_Macros;
        std::unordered_map<std::string, encode::ValueExpression> m_Values;
        std::unordered_map<std::string, encode::ConditionExpression> m_Conditions;
    };
}

template<>
struct std::formatter<scc::isa::TokenType>
{
    template<typename C>
    static constexpr auto parse(C &&ctx)
    {
        return ctx.begin();
    }

    template<typename C>
    auto format(const scc::isa::TokenType value, C &&ctx) const
    {
        static const std::unordered_map<scc::isa::TokenType, const char *> map
        {
            { scc::isa::TokenType::EndOfFile, "EndOfFile" },
            { scc::isa::TokenType::EndOfLine, "EndOfLine" },
            { scc::isa::TokenType::Identifier, "Identifier" },
            { scc::isa::TokenType::Constant, "Constant" },
            { scc::isa::TokenType::Other, "Other" },
        };

        if (const auto it = map.find(value); it != map.end())
            return std::format_to(ctx.out(), "{}", it->second);

        return ctx.out();
    }
};
