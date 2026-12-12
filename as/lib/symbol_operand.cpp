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

scc::EncodingInput::Operand scc::as::SymbolOperand::Generate(
    const Fragment *user,
    std::size_t offset,
    SymbolTable &symbol_table,
    FixupTable &fixup_table) const
{
    // TODO: get ip register for platform
    // TODO: use ip register as base register
    // TODO: calculate displacement from current address to target address

    return
    {
        .Value      = {},
        .Properties = {
            {
                static_cast<std::uint32_t>(OperandProperty::HasBaseRegister),
                UINT64_C(0),
            },
            {
                static_cast<std::uint32_t>(OperandProperty::HasIndexRegister),
                UINT64_C(0),
            },
            {
                static_cast<std::uint32_t>(OperandProperty::BaseRegister),
                UINT64_MAX,
            },
            {
                static_cast<std::uint32_t>(OperandProperty::IndexRegister),
                UINT64_MAX,
            },
            {
                static_cast<std::uint32_t>(OperandProperty::Scale),
                UINT64_C(0),
            },
            {
                static_cast<std::uint32_t>(OperandProperty::Displacement),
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
