#include <scc/as/section.hpp>
#include <scc/as/symbol.hpp>

#include <scc/assert.hpp>

scc::as::Symbol::Symbol(std::string name)
    : m_Name(std::move(name)),
      m_Resolved(),
      m_Section(),
      m_Index(),
      m_Extern()
{
}

scc::as::Symbol::Symbol(Section &section, const std::size_t index, std::string name)
    : m_Name(std::move(name)),
      m_Resolved(true),
      m_Section(&section),
      m_Index(index),
      m_Extern()
{
}

void scc::as::Symbol::SetName(std::string name)
{
    m_Name = std::move(name);
}

void scc::as::Symbol::SetLocation(Section &section, const std::size_t index)
{
    m_Resolved = true;
    m_Section = &section;
    m_Index = index;
}

void scc::as::Symbol::SetAddress(const std::size_t address)
{
    m_Resolved = true;
    m_Section = {};
    m_Index = address;
}

const std::string &scc::as::Symbol::GetName() const
{
    return m_Name;
}

bool scc::as::Symbol::IsResolved() const
{
    return m_Resolved;
}

bool scc::as::Symbol::IsImmediate() const
{
    return !m_Section;
}

scc::as::Section *scc::as::Symbol::GetSection() const
{
    return m_Section;
}

size_t scc::as::Symbol::GetIndex() const
{
    return m_Index;
}

scc::as::Fragment *scc::as::Symbol::GetFragment() const
{
    if (!m_Section || m_Index >= m_Section->size())
        return nullptr;

    return &(*m_Section)[m_Index];
}

scc::as::Immediate scc::as::Symbol::GetAddress() const
{
    if (!m_Section)
        return m_Index;

    Error("symbol is not a constant address");
}

bool scc::as::Symbol::IsExtern() const
{
    return m_Extern;
}

void scc::as::Symbol::SetExtern(const bool extern_)
{
    m_Extern = extern_;
}
