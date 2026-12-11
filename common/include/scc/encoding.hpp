#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace scc
{
    using EncodingPatternId = std::uint32_t;

    enum class ExpressionKind
    {
        Constant,
        Operand,
        Property,

        Add,
        Subtract,
        Multiply,
        Divide,
        Remainder,

        BitwiseAnd,
        BitwiseOr,
        BitwiseXOr,
        BitwiseNot,

        ShiftLeft,
        ShiftRight,

        SignExtend,
        ZeroExtend,
        Truncate,

        BitExtract,

        Select,
    };

    enum class ConditionKind
    {
        Always,
        Equal,
        NotEqual,

        LessThan,
        LessEqual,
        GreaterThan,
        GreaterEqual,

        And,
        Or,
        Not,

        IsSigned,
        IsAligned,
        FitsUnsigned,
        FitsSigned,
    };

    struct ValueExpression;
    struct ConditionExpression;

    struct ValueExpression
    {
        ExpressionKind Kind;

        std::uint64_t Constant{};
        std::uint32_t OperandIndex{};
        std::uint32_t PropertyId{};

        std::uint32_t BitOffset{};
        std::uint32_t BitWidth{};

        std::vector<ValueExpression> Values;
        std::vector<ConditionExpression> Conditions;
    };

    struct ConditionExpression
    {
        ConditionKind Kind;

        std::uint32_t BitWidth{};

        std::vector<ValueExpression> Values;
        std::vector<ConditionExpression> Conditions;
    };

    struct BitMapping
    {
        std::uint32_t SourceBitOffset;
        std::uint32_t DestinationBitOffset;
        std::uint32_t BitWidth;
    };

    struct EncodingNode;

    struct EncodingSequence
    {
        std::vector<EncodingNode> Nodes;
    };

    struct EncodingChoice
    {
        struct Alternative
        {
            ConditionExpression Condition;
            std::vector<EncodingNode> Nodes;
        };

        std::vector<Alternative> Alternatives;
    };

    struct EncodingEmit
    {
        std::uint32_t BitWidth;

        ValueExpression Value;

        std::vector<BitMapping> Mappings;
    };

    struct EncodingPattern
    {
        EncodingPatternId Id;
        std::string Name;

        std::vector<EncodingNode> Nodes;
    };

    struct EncodingReference
    {
        EncodingPatternId Id;

        std::vector<ValueExpression> Values;
    };

    struct EncodingNode
    {
        std::variant<
            EncodingSequence,
            EncodingChoice,
            EncodingEmit,
            EncodingReference
        > Data;
    };

    struct Encoding
    {
        Encoding(EncodingNode node);
        Encoding(std::vector<EncodingNode> nodes);

        std::vector<EncodingNode> Nodes;
    };

    enum class OperandProperty : std::uint32_t
    {
        RegisterNumber,
        BaseRegister,
        IndexRegister,
        Scale,
        Displacement,
    };

    namespace encode
    {
        ValueExpression Constant(std::uint64_t value);
        ValueExpression Operand(std::uint32_t index);
        ValueExpression Property(std::uint32_t operand_index, std::uint32_t property_id);
        ValueExpression Property(std::uint32_t operand_index, OperandProperty property_id);

        ValueExpression Unary(ExpressionKind kind, ValueExpression value);
        ValueExpression Binary(ExpressionKind kind, ValueExpression lhs, ValueExpression rhs);

        ValueExpression BitwiseAnd(ValueExpression lhs, ValueExpression rhs);
        ValueExpression BitwiseOr(ValueExpression lhs, ValueExpression rhs);
        ValueExpression BitwiseXOr(ValueExpression lhs, ValueExpression rhs);
        
        ValueExpression BitwiseAnd(ValueExpression lhs, std::uint64_t rhs);
        ValueExpression BitwiseOr(ValueExpression lhs, std::uint64_t rhs);
        ValueExpression BitwiseXOr(ValueExpression lhs, std::uint64_t rhs);
        
        ValueExpression BitwiseAnd(std::uint64_t lhs, ValueExpression rhs);
        ValueExpression BitwiseOr(std::uint64_t lhs, ValueExpression rhs);
        ValueExpression BitwiseXOr(std::uint64_t lhs, ValueExpression rhs);
        
        ValueExpression ShiftLeft(ValueExpression lhs, ValueExpression rhs);
        ValueExpression ShiftRight(ValueExpression lhs, ValueExpression rhs);

        ValueExpression ShiftLeft(ValueExpression lhs, std::uint64_t rhs);
        ValueExpression ShiftRight(ValueExpression lhs, std::uint64_t rhs);

        ValueExpression ShiftLeft(std::uint64_t lhs, ValueExpression rhs);
        ValueExpression ShiftRight(std::uint64_t lhs, ValueExpression rhs);

        ValueExpression BitExtract(ValueExpression value, std::uint32_t bit_offset, std::uint32_t bit_width);
        ValueExpression Select(ConditionExpression condition, ValueExpression then_value, ValueExpression else_value);

        ValueExpression RegisterNumber(std::uint32_t operand_index);
        ValueExpression BaseRegister(std::uint32_t operand_index);
        ValueExpression IndexRegister(std::uint32_t operand_index);
        ValueExpression Scale(std::uint32_t operand_index);
        ValueExpression Displacement(std::uint32_t operand_index);

        ConditionExpression Always();

        ConditionExpression Equal(ValueExpression lhs, ValueExpression rhs);
        ConditionExpression Equal(std::uint64_t lhs, ValueExpression rhs);
        ConditionExpression Equal(ValueExpression lhs, std::uint64_t rhs);

        EncodingNode Sequence(std::vector<EncodingNode> nodes);
        EncodingNode Choice(std::vector<EncodingChoice::Alternative> alternatives);
        EncodingNode Emit(std::uint32_t bit_width, ValueExpression value, std::vector<BitMapping> mappings = {});
        EncodingNode Reference(EncodingPatternId id, std::vector<ValueExpression> values);
    }
}
