#pragma once

#include <cstdint>
#include <functional>
#include <variant>
#include <vector>

namespace scc
{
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
        Never,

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

    struct EncodingInput
    {
        struct Operand
        {
            std::uint64_t Value{};
            std::unordered_map<std::uint32_t, std::uint64_t> Properties;
        };

        std::vector<Operand> Operands;
    };

    struct ValueExpression
    {
        [[nodiscard]] std::uint64_t Evaluate(const EncodingInput &input) const;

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
        [[nodiscard]] bool Evaluate(const EncodingInput &input) const;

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

    struct EncodingNode
    {
        void Evaluate(
            const EncodingInput &input,
            std::vector<std::uint8_t> &buffer) const;
        void Evaluate(
            const EncodingInput &input,
            std::vector<std::uint8_t> &buffer,
            std::size_t offset) const;
        void Evaluate(
            const EncodingInput &input,
            std::vector<std::uint8_t> &buffer,
            const std::function<void(std::vector<std::uint8_t> &, std::uint8_t)> &emit) const;

        std::variant<
            EncodingSequence,
            EncodingChoice,
            EncodingEmit
        > Data;
    };

    enum class OperandProperty : std::uint32_t
    {
        HasBaseRegister,
        HasIndexRegister,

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
        ValueExpression Select(ConditionExpression condition, ValueExpression then_value, std::uint64_t else_value);
        ValueExpression Select(ConditionExpression condition, std::uint64_t then_value, ValueExpression else_value);
        ValueExpression Select(ConditionExpression condition, std::uint64_t then_value, std::uint64_t else_value);
        ValueExpression Select(bool condition, ValueExpression then_value, ValueExpression else_value);
        ValueExpression Select(bool condition, ValueExpression then_value, std::uint64_t else_value);
        ValueExpression Select(bool condition, std::uint64_t then_value, ValueExpression else_value);
        ValueExpression Select(bool condition, std::uint64_t then_value, std::uint64_t else_value);

        ValueExpression BaseRegister(std::uint32_t operand_index);
        ValueExpression IndexRegister(std::uint32_t operand_index);

        ValueExpression Scale(std::uint32_t operand_index);
        ValueExpression Displacement(std::uint32_t operand_index);

        ConditionExpression HasBaseRegister(std::uint32_t operand_index);
        ConditionExpression HasIndexRegister(std::uint32_t operand_index);

        ConditionExpression Always();
        ConditionExpression Never();

        ConditionExpression Equal(ValueExpression lhs, ValueExpression rhs);
        ConditionExpression Equal(std::uint64_t lhs, ValueExpression rhs);
        ConditionExpression Equal(ValueExpression lhs, std::uint64_t rhs);

        ConditionExpression NotEqual(ValueExpression lhs, ValueExpression rhs);
        ConditionExpression NotEqual(std::uint64_t lhs, ValueExpression rhs);
        ConditionExpression NotEqual(ValueExpression lhs, std::uint64_t rhs);

        ConditionExpression LessThan(ValueExpression lhs, ValueExpression rhs);
        ConditionExpression LessThan(std::uint64_t lhs, ValueExpression rhs);
        ConditionExpression LessThan(ValueExpression lhs, std::uint64_t rhs);

        ConditionExpression LessEqual(ValueExpression lhs, ValueExpression rhs);
        ConditionExpression LessEqual(std::uint64_t lhs, ValueExpression rhs);
        ConditionExpression LessEqual(ValueExpression lhs, std::uint64_t rhs);

        ConditionExpression GreaterThan(ValueExpression lhs, ValueExpression rhs);
        ConditionExpression GreaterThan(std::uint64_t lhs, ValueExpression rhs);
        ConditionExpression GreaterThan(ValueExpression lhs, std::uint64_t rhs);

        ConditionExpression GreaterEqual(ValueExpression lhs, ValueExpression rhs);
        ConditionExpression GreaterEqual(std::uint64_t lhs, ValueExpression rhs);
        ConditionExpression GreaterEqual(ValueExpression lhs, std::uint64_t rhs);

        ConditionExpression And(ConditionExpression lhs, ConditionExpression rhs);
        ConditionExpression And(bool lhs, ConditionExpression rhs);
        ConditionExpression And(ConditionExpression lhs, bool rhs);
        ConditionExpression Or(ConditionExpression lhs, ConditionExpression rhs);
        ConditionExpression Or(bool lhs, ConditionExpression rhs);
        ConditionExpression Or(ConditionExpression lhs, bool rhs);
        ConditionExpression Not(ConditionExpression condition);

        ConditionExpression FitsUnsigned(ValueExpression value, std::uint32_t bit_width);
        ConditionExpression FitsSigned(ValueExpression value, std::uint32_t bit_width);

        EncodingNode Sequence(std::vector<EncodingNode> nodes);
        EncodingNode Choice(std::vector<EncodingChoice::Alternative> alternatives);
        EncodingNode Emit(std::uint32_t bit_width, ValueExpression value, std::vector<BitMapping> mappings = {});
        EncodingNode Emit(std::uint32_t bit_width, std::uint64_t value, std::vector<BitMapping> mappings = {});

        inline ValueExpression operator&(ValueExpression lhs, ValueExpression rhs)
        {
            return BitwiseAnd(std::move(lhs), std::move(rhs));
        }

        inline ValueExpression operator&(std::uint64_t lhs, ValueExpression rhs)
        {
            return BitwiseAnd(lhs, std::move(rhs));
        }

        inline ValueExpression operator&(ValueExpression lhs, std::uint64_t rhs)
        {
            return BitwiseAnd(std::move(lhs), rhs);
        }

        inline ValueExpression operator|(ValueExpression lhs, ValueExpression rhs)
        {
            return BitwiseOr(std::move(lhs), std::move(rhs));
        }

        inline ValueExpression operator|(std::uint64_t lhs, ValueExpression rhs)
        {
            return BitwiseOr(lhs, std::move(rhs));
        }

        inline ValueExpression operator|(ValueExpression lhs, std::uint64_t rhs)
        {
            return BitwiseOr(std::move(lhs), rhs);
        }

        inline ValueExpression operator^(ValueExpression lhs, ValueExpression rhs)
        {
            return BitwiseXOr(std::move(lhs), std::move(rhs));
        }

        inline ValueExpression operator^(std::uint64_t lhs, ValueExpression rhs)
        {
            return BitwiseXOr(lhs, std::move(rhs));
        }

        inline ValueExpression operator^(ValueExpression lhs, std::uint64_t rhs)
        {
            return BitwiseXOr(std::move(lhs), rhs);
        }

        inline ValueExpression operator<<(ValueExpression lhs, ValueExpression rhs)
        {
            return ShiftLeft(std::move(lhs), std::move(rhs));
        }

        inline ValueExpression operator<<(std::uint64_t lhs, ValueExpression rhs)
        {
            return ShiftLeft(lhs, std::move(rhs));
        }

        inline ValueExpression operator<<(ValueExpression lhs, std::uint64_t rhs)
        {
            return ShiftLeft(std::move(lhs), rhs);
        }

        inline ValueExpression operator>>(ValueExpression lhs, ValueExpression rhs)
        {
            return ShiftRight(std::move(lhs), std::move(rhs));
        }

        inline ValueExpression operator>>(std::uint64_t lhs, ValueExpression rhs)
        {
            return ShiftRight(lhs, std::move(rhs));
        }

        inline ValueExpression operator>>(ValueExpression lhs, std::uint64_t rhs)
        {
            return ShiftRight(std::move(lhs), rhs);
        }

        inline ConditionExpression operator==(ValueExpression lhs, ValueExpression rhs)
        {
            return Equal(std::move(lhs), std::move(rhs));
        }

        inline ConditionExpression operator==(std::uint64_t lhs, ValueExpression rhs)
        {
            return Equal(lhs, std::move(rhs));
        }

        inline ConditionExpression operator==(ValueExpression lhs, std::uint64_t rhs)
        {
            return Equal(std::move(lhs), rhs);
        }

        inline ConditionExpression operator!=(ValueExpression lhs, ValueExpression rhs)
        {
            return NotEqual(std::move(lhs), std::move(rhs));
        }

        inline ConditionExpression operator!=(std::uint64_t lhs, ValueExpression rhs)
        {
            return NotEqual(lhs, std::move(rhs));
        }

        inline ConditionExpression operator!=(ValueExpression lhs, std::uint64_t rhs)
        {
            return NotEqual(std::move(lhs), rhs);
        }

        inline ConditionExpression operator<(ValueExpression lhs, ValueExpression rhs)
        {
            return LessThan(std::move(lhs), std::move(rhs));
        }

        inline ConditionExpression operator<(std::uint64_t lhs, ValueExpression rhs)
        {
            return LessThan(lhs, std::move(rhs));
        }

        inline ConditionExpression operator<(ValueExpression lhs, std::uint64_t rhs)
        {
            return LessThan(std::move(lhs), rhs);
        }

        inline ConditionExpression operator<=(ValueExpression lhs, ValueExpression rhs)
        {
            return LessEqual(std::move(lhs), std::move(rhs));
        }

        inline ConditionExpression operator<=(std::uint64_t lhs, ValueExpression rhs)
        {
            return LessEqual(lhs, std::move(rhs));
        }

        inline ConditionExpression operator<=(ValueExpression lhs, std::uint64_t rhs)
        {
            return LessEqual(std::move(lhs), rhs);
        }

        inline ConditionExpression operator>(ValueExpression lhs, ValueExpression rhs)
        {
            return GreaterThan(std::move(lhs), std::move(rhs));
        }

        inline ConditionExpression operator>(std::uint64_t lhs, ValueExpression rhs)
        {
            return GreaterThan(lhs, std::move(rhs));
        }

        inline ConditionExpression operator>(ValueExpression lhs, std::uint64_t rhs)
        {
            return GreaterThan(std::move(lhs), rhs);
        }

        inline ConditionExpression operator>=(ValueExpression lhs, ValueExpression rhs)
        {
            return GreaterEqual(std::move(lhs), std::move(rhs));
        }

        inline ConditionExpression operator>=(std::uint64_t lhs, ValueExpression rhs)
        {
            return GreaterEqual(lhs, std::move(rhs));
        }

        inline ConditionExpression operator>=(ValueExpression lhs, std::uint64_t rhs)
        {
            return GreaterEqual(std::move(lhs), rhs);
        }

        inline ConditionExpression operator&&(ConditionExpression lhs, ConditionExpression rhs)
        {
            return And(std::move(lhs), std::move(rhs));
        }

        inline ConditionExpression operator&&(bool lhs, ConditionExpression rhs)
        {
            return And(lhs, std::move(rhs));
        }

        inline ConditionExpression operator&&(ConditionExpression lhs, bool rhs)
        {
            return And(std::move(lhs), rhs);
        }

        inline ConditionExpression operator||(ConditionExpression lhs, ConditionExpression rhs)
        {
            return Or(std::move(lhs), std::move(rhs));
        }

        inline ConditionExpression operator||(bool lhs, ConditionExpression rhs)
        {
            return Or(lhs, std::move(rhs));
        }

        inline ConditionExpression operator||(ConditionExpression lhs, bool rhs)
        {
            return Or(std::move(lhs), rhs);
        }

        inline ConditionExpression operator!(ConditionExpression condition)
        {
            return Not(std::move(condition));
        }
    }
}
