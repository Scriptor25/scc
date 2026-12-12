#include <scc/ir/type.hpp>

#include <scc/assert.hpp>

scc::ir::Type::Type(Context &context, const Kind kind)
    : m_Context(context),
      m_Kind(kind)
{
}

scc::ir::Context &scc::ir::Type::GetContext() const
{
    return m_Context;
}

scc::ir::Kind scc::ir::Type::GetKind() const
{
    return m_Kind;
}

const scc::ir::Type *scc::ir::Type::GetElement() const
{
    Error("type does not have a single element");
}

size_t scc::ir::Type::GetElementCount() const
{
    return 0;
}

const scc::ir::Type *scc::ir::Type::GetElement(const std::size_t index) const
{
    ErrorOutOfBounds(index, 0);
}

std::ostream &scc::ir::operator<<(std::ostream &stream, const Type *type)
{
    return type->Print(stream);
}
