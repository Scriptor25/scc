#include <scc/as/operand.hpp>

#include <scc/platform.hpp>

#include <ostream>

scc::as::MemoryOperand::MemoryOperand(
    const Platform &platform,
    const int64_t displacement)
    : Operand(platform),
      m_Displacement(displacement),
      m_Scale()
{
}

scc::as::MemoryOperand::MemoryOperand(
    const Platform &platform,
    const int64_t displacement,
    const std::optional<Register> base_register,
    const std::optional<Register> index_register,
    const uint8_t scale)
    : Operand(platform),
      m_Displacement(displacement),
      m_BaseRegister(base_register),
      m_IndexRegister(index_register),
      m_Scale(scale)
{
}

bool scc::as::MemoryOperand::Matches(const platform::OperandConstraint &constraint) const
{
    return constraint.Kind == platform::OperandKind::Memory;
}

scc::encode::EncodingInput::Operand scc::as::MemoryOperand::Generate(
    const Fragment *,
    std::size_t,
    SymbolTable &,
    FixupTable &) const
{
    std::uint64_t base_register;
    if (m_BaseRegister)
    {
        const auto &view = m_Platform.ISA.RegisterViews.at(*m_BaseRegister);
        base_register = view.Code;
    }
    else
        base_register = ~std::uint64_t{};

    std::uint64_t index_register;
    if (m_IndexRegister)
    {
        const auto &view = m_Platform.ISA.RegisterViews.at(*m_IndexRegister);
        index_register = view.Code;
    }
    else
        index_register = ~std::uint64_t{};

    return
    {
        .Value      = {},
        .Properties = {
            {
                static_cast<std::uint32_t>(encode::OperandProperty::HasBaseRegister),
                m_BaseRegister.has_value() ? UINT64_C(1) : UINT64_C(0),
            },
            {
                static_cast<std::uint32_t>(encode::OperandProperty::HasIndexRegister),
                m_IndexRegister.has_value() ? UINT64_C(1) : UINT64_C(0),
            },
            {
                static_cast<std::uint32_t>(encode::OperandProperty::BaseRegister),
                base_register,
            },
            {
                static_cast<std::uint32_t>(encode::OperandProperty::IndexRegister),
                index_register,
            },
            {
                static_cast<std::uint32_t>(encode::OperandProperty::Scale),
                static_cast<std::uint64_t>(m_Scale),
            },
            {
                static_cast<std::uint32_t>(encode::OperandProperty::Displacement),
                static_cast<std::uint64_t>(m_Displacement),
            },
        },
    };
}

std::ostream &scc::as::MemoryOperand::Print(std::ostream &stream) const
{
    PrintSelector(stream);

    if (!m_BaseRegister || m_Displacement)
        stream << std::dec << m_Displacement;

    if (!m_BaseRegister)
        return stream;

    stream << "(%" << m_Platform.ISA.FindRegisterView(*m_BaseRegister)->CanonicalName();

    if (m_IndexRegister)
    {
        stream << ", %" << m_Platform.ISA.FindRegisterView(*m_IndexRegister)->CanonicalName();

        if (m_Scale)
            stream << ", " << std::dec << m_Scale;
    }

    return stream << ')';
}

int64_t scc::as::MemoryOperand::GetDisplacement() const
{
    return m_Displacement;
}

bool scc::as::MemoryOperand::HasBaseRegister() const
{
    return !!m_BaseRegister;
}

scc::Register scc::as::MemoryOperand::GetBaseRegister() const
{
    return *m_BaseRegister;
}

bool scc::as::MemoryOperand::HasIndexRegister() const
{
    return !!m_IndexRegister;
}

scc::Register scc::as::MemoryOperand::GetIndexRegister() const
{
    return *m_IndexRegister;
}

uint8_t scc::as::MemoryOperand::GetScale() const
{
    return m_Scale;
}
