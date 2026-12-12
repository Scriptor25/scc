#include <scc/platform.hpp>
#include <scc/as/module.hpp>

scc::as::Module::Module(const Platform &platform)
    : m_Platform(platform)
{
}

const scc::Platform &scc::as::Module::GetPlatform() const
{
    return m_Platform;
}

scc::as::Section *scc::as::Module::CreateSection(std::string name)
{
    m_Sections.push_back(std::make_unique<Section>(this, std::move(name)));

    return m_Sections.back().get();
}

scc::as::Symbol *scc::as::Module::CreateSymbol(std::string name)
{
    m_Symbols.push_back(std::make_unique<Symbol>(std::move(name)));

    return m_Symbols.back().get();
}

scc::as::Symbol *scc::as::Module::CreateSymbol(Section &section, const std::size_t index, std::string name)
{
    m_Symbols.push_back(std::make_unique<Symbol>(section, index, std::move(name)));

    return m_Symbols.back().get();
}

scc::as::Section *scc::as::Module::GetSection(const std::string &name) const
{
    for (auto &section : m_Sections)
        if (section->GetName() == name)
            return section.get();

    return {};
}

scc::as::Symbol *scc::as::Module::GetSymbol(const std::string &name) const
{
    for (auto &symbol : m_Symbols)
        if (symbol->GetName() == name)
            return symbol.get();

    return {};
}

std::vector<scc::as::Symbol *> scc::as::Module::GetSymbols(const Section &section, const std::size_t index) const
{
    std::vector<Symbol *> symbols;

    for (auto &symbol : m_Symbols)
        if (symbol->GetSection() == &section && symbol->GetIndex() == index)
            symbols.push_back(symbol.get());

    return symbols;
}

std::vector<scc::as::Symbol *> scc::as::Module::GetSymbols(const Fragment &fragment) const
{
    std::vector<Symbol *> symbols;

    for (auto &symbol : m_Symbols)
        if (symbol->GetFragment() == &fragment)
            symbols.push_back(symbol.get());

    return symbols;
}

scc::as::Section *scc::as::Module::GetOrCreateSection(const std::string &name)
{
    if (auto *ptr = GetSection(name))
        return ptr;

    return CreateSection(name);
}

scc::as::Symbol *scc::as::Module::GetOrCreateSymbol(const std::string &name)
{
    if (auto *ptr = GetSymbol(name))
        return ptr;

    return CreateSymbol(name);
}

std::ostream &scc::as::Module::Print(std::ostream &stream) const
{
    for (auto &section : m_Sections)
        section->Print(stream);

    return stream;
}

void scc::as::Module::Encode(std::vector<uint8_t> &buffer) const
{
    SymbolTable symbol_table;
    FixupTable fixup_table;

    auto resolve_symbols = [this, &buffer, &symbol_table, &fixup_table](const Section &section, const std::size_t index)
    {
        const auto address = buffer.size();

        for (const auto *symbol : GetSymbols(section, index))
        {
            symbol_table[symbol] = address;

            auto it = fixup_table.find(symbol);
            if (it == fixup_table.end())
                continue;

            const auto entries = std::move(it->second);
            fixup_table.erase(it);

            for (const auto &[user, offset] : entries)
                user->Encode(buffer, symbol_table, fixup_table, offset);
        }
    };

    for (const auto &section : m_Sections)
    {
        for (std::size_t i = 0; i < section->size(); ++i)
        {
            resolve_symbols(*section, i);

            (*section)[i].Encode(buffer, symbol_table, fixup_table);
        }

        resolve_symbols(*section, section->size());
    }

    // TODO: write symbol table, fixup table and buffer to object file
}
