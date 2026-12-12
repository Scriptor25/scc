#pragma once

#include <scc/ir/constant.hpp>
#include <scc/ir/ir.hpp>
#include <scc/ir/type.hpp>

#include <scc/common.hpp>

#include <cstdint>
#include <memory>
#include <vector>

namespace scc::ir
{
    class Context
    {
    public:
        explicit Context(const Platform &platform);
        ~Context();

        Context(const Context &) = delete;
        Context(Context &&context) noexcept;

        Context &operator=(const Context &) = delete;
        Context &operator=(Context &&context) noexcept;

        [[nodiscard]] const Platform &GetPlatform() const;

        const VoidType *GetVoidType();

        const IntType *GetInt1Type();
        const IntType *GetInt8Type();
        const IntType *GetInt16Type();
        const IntType *GetInt32Type();
        const IntType *GetInt64Type();
        const IntType *GetIntNType(uint64_t bit_width);
        const IntType *GetPtrSizeType();

        const FloatType *GetFloat32Type();
        const FloatType *GetFloat64Type();
        const FloatType *GetFloatNType(uint64_t bit_width);

        const PointerType *GetPointerType();

        const ArrayType *GetArrayType(const Type *element, uint64_t length);
        const VectorType *GetVectorType(const Type *element, uint64_t length);

        const StructType *GetStructType(std::vector<const Type *> elements);

        const FunctionType *GetFunctionType(const Type *result, std::vector<const Type *> arguments, bool variadic);

        ConstantInt *GetInt1(bool value);
        ConstantInt *GetInt8(uint8_t value);
        ConstantInt *GetInt16(uint16_t value);
        ConstantInt *GetInt32(uint32_t value);
        ConstantInt *GetInt64(uint64_t value);
        ConstantInt *GetIntN(uint64_t bit_width, uint64_t value);
        ConstantInt *GetInt(const IntType *type, uint64_t value);
        ConstantInt *GetPtrSize(uint64_t value);

        ConstantFloat *GetFloat32(float32_t value);
        ConstantFloat *GetFloat64(float64_t value);
        ConstantFloat *GetFloatN(uint64_t bit_width, float64_t value);
        ConstantFloat *GetFloat(const FloatType *type, float64_t value);

        ConstantArray *GetArray(std::vector<Constant *> elements);
        ConstantArray *GetArray(const ArrayType *type, std::vector<Constant *> elements);
        ConstantArray *GetArray(std::string_view value);

        ConstantVector *GetVector(std::vector<Constant *> elements);
        ConstantVector *GetVector(const VectorType *type, std::vector<Constant *> elements);

        ConstantStruct *GetStruct(std::vector<Constant *> elements);
        ConstantStruct *GetStruct(const StructType *type, std::vector<Constant *> elements);

    private:
        template<std::derived_from<Type> T, typename... Args>
        const T *Get(Args &&... args)
        {
            auto type = std::make_unique < T > (*this, std::forward<Args>(args)...);
            auto *ptr = type.get();

            for (const auto &entry : m_Types)
                if (entry->Compare(ptr))
                    return dynamic_cast<T *>(entry.get());

            m_Types.push_back(std::move(type));

            return ptr;
        }

        template<std::derived_from<Constant> T, typename... Args>
        T *Get(Args &&... args)
        {
            auto constant = std::make_unique < T > (std::forward<Args>(args)...);
            auto *ptr = constant.get();

            for (const auto &entry : m_Constants)
                if (entry->Compare(ptr))
                    return dynamic_cast<T *>(entry.get());

            m_Constants.push_back(std::move(constant));

            return ptr;
        }

        const Platform *m_Platform;

        std::vector<std::unique_ptr<Type>> m_Types;
        std::vector<std::unique_ptr<Constant>> m_Constants;
    };
}
