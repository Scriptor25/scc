#include <scc/as/fragment.hpp>
#include <scc/as/operand.hpp>
#include <scc/as/symbol.hpp>

scc::as::SymbolOperand::SymbolOperand(const Platform &platform, Symbol *symbol)
    : Operand(platform),
      m_Symbol(symbol)
{
}

bool scc::as::SymbolOperand::Matches(const platform::OperandConstraint &constraint) const
{
    return constraint.Kind == platform::OperandKind::Memory;
}

scc::encode::EncodingInput::Operand scc::as::SymbolOperand::Generate(
    const Fragment *,
    std::size_t,
    SymbolTable &,
    FixupTable &) const
{
    // TODO: get ip register for platform
    // TODO: use ip register as base register
    // TODO: calculate displacement from current address to target address

    return
    {
        .Value      = {},
        .Properties = {
            {
                static_cast<std::uint32_t>(encode::OperandProperty::HasBaseRegister),
                UINT64_C(0),
            },
            {
                static_cast<std::uint32_t>(encode::OperandProperty::HasIndexRegister),
                UINT64_C(0),
            },
            {
                static_cast<std::uint32_t>(encode::OperandProperty::BaseRegister),
                UINT64_MAX,
            },
            {
                static_cast<std::uint32_t>(encode::OperandProperty::IndexRegister),
                UINT64_MAX,
            },
            {
                static_cast<std::uint32_t>(encode::OperandProperty::Scale),
                UINT64_C(0),
            },
            {
                static_cast<std::uint32_t>(encode::OperandProperty::Displacement),
                UINT64_C(0),
            },
        },
    };
}

std::ostream &scc::as::SymbolOperand::Print(std::ostream &stream) const
{
    return PrintSelector(stream) << m_Symbol->GetName();
}

scc::as::Symbol *scc::as::SymbolOperand::GetSymbol() const
{
    return m_Symbol;
}
