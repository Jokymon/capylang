#pragma once
#include "lir.hpp"
#include "parser.hpp"
#include "wasm_ir.hpp"

inline std::string flattened_field_name(const std::string& name, size_t index)
{
    return name + "." + std::to_string(index);
}

class lowering_strategy
{
public:
    virtual ~lowering_strategy() = default;

    virtual void lower_function_arguments(const lir::function_head& func_head, arguments_type& args) = 0;
    virtual void lower_function_argument(const type_kind& ty, const std::string& basename, arguments_type& args) = 0;
    virtual void lower_local_variable(const symbol& sym, wasm_function& func) = 0;
    virtual wasm_type lower_return_type(type_id return_type) = 0;
};
