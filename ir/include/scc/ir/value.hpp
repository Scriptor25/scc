#pragma once

#include <scc/ir/ir.hpp>

#include <format>
#include <iosfwd>
#include <sstream>
#include <unordered_set>

namespace scc::ir
{
    class Value
    {
    public:
        explicit Value(const Type *type);
        virtual ~Value();

        virtual std::ostream &Print(std::ostream &stream) const = 0;
        virtual std::ostream &PrintOperand(std::ostream &stream, bool print_type) const = 0;

        virtual std::ostream &PrintAssembly(std::ostream &stream, LoweringContext &context) const = 0;
        virtual std::ostream &PrintOperandAssembly(std::ostream &stream, LoweringContext &context, bool address) const;

        void Use(User *user);
        void Drop(User *user);
        void ReplaceWith(Value *with);

        bool IsUsed() const;
        std::size_t GetUseCount() const;

        bool IsPromotable() const;

        [[nodiscard]] const Type *GetType() const;

    protected:
        const Type *m_Type;

        std::unordered_set<User *> m_Uses;
    };
}

template<std::derived_from<scc::ir::Value> T>
struct std::formatter<const T *>
{
    template<typename C>
    static constexpr auto parse(C &&ctx)
    {
        return ctx.begin();
    }

    template<typename C>
    auto format(const T *value, C &&ctx) const
    {
        std::ostringstream stream;
        value->PrintOperand(stream, true);

        for (auto c : stream.view())
            *ctx.out()++ = c;

        return ctx.out();
    }
};

template<std::derived_from<scc::ir::Value> T>
struct std::formatter<T *>
{
    template<typename C>
    static constexpr auto parse(C &&ctx)
    {
        return ctx.begin();
    }

    template<typename C>
    auto format(T *value, C &&ctx) const
    {
        std::ostringstream stream;
        value->PrintOperand(stream, true);

        for (auto c : stream.view())
            *ctx.out()++ = c;

        return ctx.out();
    }
};
