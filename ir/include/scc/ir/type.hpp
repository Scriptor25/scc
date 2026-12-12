#pragma once

#include <scc/ir/ir.hpp>

#include <format>
#include <sstream>
#include <vector>

namespace scc::ir
{
    enum class Kind
    {
        Void,
        Int,
        Float,
        Pointer,
        Array,
        Vector,
        Struct,
        Function,
    };

    class Type
    {
    public:
        explicit Type(Context &context, Kind kind);
        virtual ~Type() = default;

        [[nodiscard]] virtual bool Compare(Type *) const = 0;
        [[nodiscard]] virtual std::size_t GetSize() const = 0;
        [[nodiscard]] virtual std::size_t GetAlign() const = 0;
        [[nodiscard]] virtual bool IsElement() const = 0;

        virtual std::ostream &Print(std::ostream &stream) const = 0;

        [[nodiscard]] Context &GetContext() const;
        [[nodiscard]] Kind GetKind() const;

        [[nodiscard]] virtual const Type *GetElement() const;

        [[nodiscard]] virtual std::size_t GetElementCount() const;
        [[nodiscard]] virtual const Type *GetElement(size_t index) const;

    protected:
        Context &m_Context;
        Kind m_Kind;
    };

    class VoidType : public Type
    {
    public:
        explicit VoidType(Context &context);

        [[nodiscard]] bool Compare(Type *type) const override;
        [[nodiscard]] std::size_t GetSize() const override;
        [[nodiscard]] std::size_t GetAlign() const override;
        [[nodiscard]] bool IsElement() const override;

        std::ostream &Print(std::ostream &stream) const override;
    };

    class IntType : public Type
    {
    public:
        explicit IntType(Context &context, std::size_t bit_width);

        [[nodiscard]] bool Compare(Type *type) const override;
        [[nodiscard]] std::size_t GetSize() const override;
        [[nodiscard]] std::size_t GetAlign() const override;
        [[nodiscard]] bool IsElement() const override;

        std::ostream &Print(std::ostream &stream) const override;

        [[nodiscard]] std::size_t GetBitWidth() const;

    private:
        std::size_t m_BitWidth;
    };

    class FloatType : public Type
    {
    public:
        explicit FloatType(Context &context, std::size_t bit_width);

        [[nodiscard]] bool Compare(Type *type) const override;
        [[nodiscard]] std::size_t GetSize() const override;
        [[nodiscard]] std::size_t GetAlign() const override;
        [[nodiscard]] bool IsElement() const override;

        std::ostream &Print(std::ostream &stream) const override;

        [[nodiscard]] std::size_t GetBitWidth() const;

    private:
        std::size_t m_BitWidth;
    };

    class PointerType : public Type
    {
    public:
        explicit PointerType(Context &context);

        [[nodiscard]] bool Compare(Type *type) const override;
        [[nodiscard]] std::size_t GetSize() const override;
        [[nodiscard]] std::size_t GetAlign() const override;
        [[nodiscard]] bool IsElement() const override;

        std::ostream &Print(std::ostream &stream) const override;
    };

    class ArrayType : public Type
    {
    public:
        explicit ArrayType(Context &context, const Type *element, std::size_t element_count);

        [[nodiscard]] bool Compare(Type *type) const override;
        [[nodiscard]] std::size_t GetSize() const override;
        [[nodiscard]] std::size_t GetAlign() const override;
        [[nodiscard]] bool IsElement() const override;

        std::ostream &Print(std::ostream &stream) const override;

        [[nodiscard]] const Type *GetElement() const override;

        [[nodiscard]] std::size_t GetElementCount() const override;
        [[nodiscard]] const Type *GetElement(size_t index) const override;

    private:
        const Type *m_Element;
        std::size_t m_ElementCount;
    };

    class VectorType : public Type
    {
    public:
        explicit VectorType(Context &context, const Type *element, std::size_t element_count);

        [[nodiscard]] bool Compare(Type *type) const override;
        [[nodiscard]] std::size_t GetSize() const override;
        [[nodiscard]] std::size_t GetAlign() const override;
        [[nodiscard]] bool IsElement() const override;

        std::ostream &Print(std::ostream &stream) const override;

        [[nodiscard]] const Type *GetElement() const override;

        [[nodiscard]] std::size_t GetElementCount() const override;
        [[nodiscard]] const Type *GetElement(size_t index) const override;

    private:
        const Type *m_Element;
        std::size_t m_ElementCount;
    };

    class StructType : public Type
    {
    public:
        explicit StructType(Context &context, std::vector<const Type *> elements);

        [[nodiscard]] bool Compare(Type *type) const override;
        [[nodiscard]] std::size_t GetSize() const override;
        [[nodiscard]] std::size_t GetAlign() const override;
        [[nodiscard]] bool IsElement() const override;

        std::ostream &Print(std::ostream &stream) const override;

        [[nodiscard]] std::size_t GetElementCount() const override;
        [[nodiscard]] const Type *GetElement(size_t index) const override;

        [[nodiscard]] std::vector<const Type *>::const_iterator begin() const;
        [[nodiscard]] std::vector<const Type *>::const_iterator end() const;

    private:
        std::vector<const Type *> m_Elements;
    };

    class FunctionType : public Type
    {
    public:
        explicit FunctionType(
            Context &context,
            const Type *result,
            std::vector<const Type *> arguments,
            bool variadic);

        [[nodiscard]] bool Compare(Type *type) const override;
        [[nodiscard]] std::size_t GetSize() const override;
        [[nodiscard]] std::size_t GetAlign() const override;
        [[nodiscard]] bool IsElement() const override;

        std::ostream &Print(std::ostream &stream) const override;

        [[nodiscard]] const Type *GetResult() const;

        [[nodiscard]] std::size_t GetArgumentCount() const;
        [[nodiscard]] const Type *GetArgument(size_t index) const;

        [[nodiscard]] std::vector<const Type *>::const_iterator begin() const;
        [[nodiscard]] std::vector<const Type *>::const_iterator end() const;

        [[nodiscard]] bool IsVariadic() const;

    private:
        const Type *m_Result;
        std::vector<const Type *> m_Arguments;
        bool m_Variadic;
    };
}

template<std::derived_from<scc::ir::Type> T>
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
        value->Print(stream);

        for (auto c : stream.view())
            *ctx.out()++ = c;

        return ctx.out();
    }
};

template<std::derived_from<scc::ir::Type> T>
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
        value->Print(stream);

        for (auto c : stream.view())
            *ctx.out()++ = c;

        return ctx.out();
    }
};
