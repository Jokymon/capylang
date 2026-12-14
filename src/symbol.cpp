#include "symbol.hpp"
#include <ranges>

bool function_type::is_call_signature_compatible(const function_type& expected, const context& ctx) const
{
    if (parameter_types.size() != expected.parameter_types.size())
    {
        return false;
    }
    for (auto [actual_type, expected_type] : std::views::zip(parameter_types, expected.parameter_types))
    {
        if (!ctx.is_assignable(actual_type, expected_type))
        {
            return false;
        }
    }
    return true;
}

std::string function_type::repr_call_sig(const context& ctx) const
{
    std::string r = "(";
    if (parameter_types.size() > 0)
    {
        r += ctx.repr(parameter_types[0]);

        size_t index = 1;
        while (index < parameter_types.size())
        {
            r += ", " + ctx.repr(parameter_types[index]);
            index++;
        }
    }

    r += ")";
    return r;
}

context::context()
: BUILTIN_STRING{0}
{
    // reserve entry for ILLEGAL_TYPE
    types.emplace_back(type_var{});
    // reserve entry for ILLEGAL_SYMBOL
    symbols.emplace_back(symbol{
        .name = "_error",
        .symbol_type = ILLEGAL_TYPE,
        .signature = function_signature{},
        .kind = symbol_kind::error,
        .mutab = false,
        .is_assigned = true,
        .is_intrinsic = false,
    });
}

type_id context::intern_primitive(primitive_type p_type)
{
    type_kind kind = p_type;
    auto it = interned.find(kind);
    if (it != interned.end())
    {
        return it->second;
    }

    type_id id{static_cast<std::uint32_t>(types.size())};
    types.emplace_back(kind);
    interned.emplace(kind, id);

    return id;
}

type_id context::intern(const type_kind& type)
{
    auto it = interned.find(type);
    if (it != interned.end())
    {
        return it->second;
    }

    type_id id{static_cast<std::uint32_t>(types.size())};
    types.emplace_back(type);
    interned.emplace(type, id);

    return id;
}

type_id context::create_type_var()
{
    type_id id{static_cast<std::uint32_t>(types.size())};
    types.emplace_back(type_var{std::nullopt});
    return id;
}

bool context::is_primitive_type(type_id type_idx, primitive_type p_type) const
{
    auto primitive = primitive_type_of(type_idx);
    return primitive.has_value() && primitive.value() == p_type;
}

bool context::is_record_type(type_id type_idx) const
{
    auto t = types[to_index(type_idx)];
    if (!std::holds_alternative<type_kind>(t))
        return false;

    auto kind = std::get<type_kind>(t);
    return std::holds_alternative<record_type>(kind);
}

bool context::is_pointer_type(type_id type_idx) const
{
    auto t = types[to_index(type_idx)];
    auto* p = get_type_from_node<pointer_type>(t);
    return p != nullptr;
}

bool context::is_array_type(type_id type_idx) const
{
    return get_type_from_node<array_type>(types[to_index(type_idx)]) != nullptr;
}

bool context::is_type_var(type_id type_idx) const
{
    auto t = types[to_index(type_idx)];
    return std::holds_alternative<type_var>(t);
}

bool context::is_resolved(type_id type_idx) const
{
    auto entry = types[to_index(type_idx)];
    // if this entry is not a type variable, then it is a concrete type and
    // therefore by definition always resolved
    if (!std::holds_alternative<type_var>(entry))
    {
        return true;
    }

    // the type variable has an unresolved parent, so it is definitly not
    // resolved
    auto var = std::get<type_var>(entry);
    if (!var.parent.has_value())
    {
        return false;
    }

    // the parent of this type variable is resolved, so now we need to check
    // if also all parents are resolved with it
    return is_resolved(var.parent.value());
}

type_id context::resolved_type(type_id type_idx) const
{
    auto entry = types[to_index(type_idx)];
    // if this entry is not a type variable, we just return whatever index
    // we just got. This also serves as recursion anchor
    if (!std::holds_alternative<type_var>(entry))
    {
        return type_idx;
    }

    // we found a type variable so let's check if it is already resolved and has
    // a parent value. If it is not resolved, we return the index of the type
    // variable as is.
    auto var = std::get<type_var>(entry);
    if (!var.parent.has_value())
    {
        return type_idx;
    }

    // the type variable is resolved to another type so we have to recurse into
    // it. That other type is either a concrete type in which case the recursion
    // anchor is reached or it is another type variable which refers to yet
    // another type entry.
    return resolved_type(var.parent.value());
}

bool context::resolve(type_id idx1, type_id idx2)
{
    if (is_resolved(idx1) && !is_resolved(idx2))
    {
        std::get<type_var>(types[to_index(idx2)]).parent = idx1;
        return true;
    }
    else if (!is_resolved(idx1) && is_resolved(idx2))
    {
        std::get<type_var>(types[to_index(idx1)]).parent = idx2;
        return true;
    }
    // TODO: actually, if both are unresolved, we should just be able to assign
    // the parent of one to the other. But do we already cover all the corner
    // cases that way?
    return false;
}

bool context::is_assignable(type_id actual_type, type_id expected_type) const
{
    // Invalid expressions must not become assignable through type resolution.
    if (actual_type == ILLEGAL_TYPE || expected_type == ILLEGAL_TYPE)
    {
        return false;
    }

    const auto actual_id = resolved_type(actual_type);
    const auto expected_id = resolved_type(expected_type);
    if (actual_id == expected_id)
    {
        return true;
    }

    const auto actual_target = derefed_type(actual_id);
    const auto expected_target = derefed_type(expected_id);
    if (!actual_target.has_value() || !expected_target.has_value())
    {
        return false;
    }

    const auto* actual_array = get_type_from_node<array_type>(types[to_index(actual_target.value())]);
    const auto* expected_array = get_type_from_node<array_type>(types[to_index(expected_target.value())]);
    // Fixed array pointers can initialise runtime-length arrays of the same element type.
    return actual_array != nullptr && expected_array != nullptr &&
        actual_array->length.has_value() && !expected_array->length.has_value() &&
        resolved_type(actual_array->element_type) == resolved_type(expected_array->element_type);
}

std::optional<type_id> context::record_behind(type_id record_or_pointer_type) const
{
    if (is_pointer_type(record_or_pointer_type))
    {
        const auto& type_spec = types[to_index(record_or_pointer_type)];
        auto* p_type = get_type_from_node<pointer_type>(type_spec);
        if (p_type == nullptr)
        {
            return std::nullopt;
        }
        return p_type->to;
    }
    return record_or_pointer_type;
}

std::optional<type_id> context::find_base_type(type_id pointer_type_idx)
{
    auto t = types[to_index(pointer_type_idx)];
    if (!std::holds_alternative<type_kind>(t))
        return std::nullopt;

    auto kind = std::get<type_kind>(t);
    if (std::holds_alternative<pointer_type>(kind))
    {
        const pointer_type& p = std::get<pointer_type>(kind);
        return find_base_type(p.to);
    }
    else
    {
        return pointer_type_idx;
    }
}

std::optional<type_id> context::derefed_type(type_id pointer_type_idx) const
{
    type_id actual_type = resolved_type(pointer_type_idx);
    auto t = types[to_index(pointer_type_idx)];
    // this shouldn't happen after calling resolved_type, but maybe we use this
    // function before all type were resolved
    if (!std::holds_alternative<type_kind>(t))
        return std::nullopt;

    auto kind = std::get<type_kind>(t);
    if (std::holds_alternative<pointer_type>(kind))
    {
        const pointer_type& p = std::get<pointer_type>(kind);
        return p.to;
    }
    return std::nullopt;
}

std::optional<record_type::indexed_field> context::record_field_entry(type_id record_type_idx, const std::string& field_name)
{
    auto t = types[to_index(record_type_idx)];
    if (!std::holds_alternative<type_kind>(t))
        return std::nullopt;

    auto kind = std::get<type_kind>(t);
    if (!std::holds_alternative<record_type>(kind))
        return std::nullopt;

    const record_type& r = std::get<record_type>(kind);

    size_t field_index = 0;
    for (const auto& field : r.fields)
    {
        if (field.first == field_name)
        {
            return record_type::indexed_field{field_index, field.second};
        }
        field_index++;
    }

    return std::nullopt;
}

std::optional<type_id> context::function_return_type(type_id function_type_idx)
{
    auto t = types[to_index(function_type_idx)];
    auto* f = get_type_from_node<function_type>(t);

    if (f == nullptr)
        return std::nullopt;

    return f->return_type;
}

std::optional<primitive_type> context::primitive_type_of(type_id type_idx) const
{
    auto t = types[to_index(type_idx)];
    auto* p = get_type_from_node<primitive_type>(t);
    if (p != nullptr)
    {
        return *p;
    }
    return std::nullopt;
}

std::string context::repr(type_id type_idx) const
{
    if ((type_idx == ILLEGAL_TYPE) || (to_index(type_idx) >= types.size()))
    {
        return "!unassigned";
    }

    const auto& typ = types[to_index(type_idx)];
    return std::visit(
        [&](const auto& t) -> std::string
        {
            using T = std::decay_t<decltype(t)>;

            if constexpr (std::is_same_v<T, type_kind>)
            {
                return std::visit(
                    [&](const auto& k) -> std::string
                    {
                        using K = std::decay_t<decltype(k)>;

                        if constexpr (std::is_same_v<K, primitive_type>)
                        {
                            switch (k)
                            {
                                case primitive_type::Void:
                                    return "void";
                                case primitive_type::Boolean:
                                    return "bool";
                                case primitive_type::Char:
                                    return "char";
                                case primitive_type::U8:
                                    return "u8";
                                case primitive_type::U16:
                                    return "u16";
                                case primitive_type::U32:
                                    return "u32";
                                case primitive_type::S8:
                                    return "s8";
                                case primitive_type::S16:
                                    return "s16";
                                case primitive_type::S32:
                                    return "s32";
                                case primitive_type::U64:
                                    return "u64";
                                case primitive_type::S64:
                                    return "s64";
                            }
                        }
                        else if constexpr (std::is_same_v<K, pointer_type>)
                        {
                            if (is_array_type(k.to))
                            {
                                return "*" + repr(k.to);
                            }
                            return repr(k.to) + "*";
                        }
                        else if constexpr (std::is_same_v<K, array_type>)
                        {
                            if (k.length.has_value())
                            {
                                return "[" + std::to_string(k.length.value()) + "]" + repr(k.element_type);
                            }
                            return "[]" + repr(k.element_type);
                        }
                        else if constexpr (std::is_same_v<K, record_type>)
                        {
                            std::string r = "record(";
                            for (const auto& field : k.fields)
                            {
                                r += field.first + ":";
                                r += repr(field.second) + ",";
                            }
                            r += ")";
                            return r;
                        }
                        else if constexpr (std::is_same_v<K, function_type>)
                        {
                            std::string r = "func";
                            r += k.repr_call_sig(*this);
                            r += " -> " + repr(k.return_type);
                            return r;
                        }
                    },
                    t
                );
            }
            else if constexpr (std::is_same_v<T, type_var>)
            {
                std::string v = "type_var(";
                if (t.parent.has_value())
                {
                    v += std::to_string(to_underlying(t.parent.value()));
                }
                else
                {
                    v += "unresolved";
                }
                v += ")";
                return v;
            }
        },
        typ
    );
}

std::string context::repr(symbol_id sym_idx) const
{
    const auto& sym = symbols[to_index(sym_idx)];
    std::string sym_kind = "";
    switch (sym.kind)
    {
        case symbol_kind::error:
            sym_kind = "error";
            break;
        case symbol_kind::global_var:
            sym_kind = "global";
            break;
        case symbol_kind::local_var:
            sym_kind = "local";
            break;
        case symbol_kind::argument:
            sym_kind = "argument";
            break;
        case symbol_kind::function:
            sym_kind = "function";
            break;
    }
    return sym.name + " (" + sym_kind + "): " + repr(sym.symbol_type);
}

symbol_id context::create_symbol(symbol sym)
{
    symbol_id id{static_cast<std::uint32_t>(symbols.size())};
    symbols.push_back(std::move(sym));
    return id;
}

symbol& context::symbol_at(symbol_id idx)
{
    return symbols[to_index(idx)];
}

const symbol& context::symbol_at(symbol_id idx) const
{
    return symbols[to_index(idx)];
}

scope* scope::get_global_scope() const
{
    scope* scope_iter = const_cast<scope*>(this);
    while (scope_iter->parent != nullptr)
    {
        scope_iter = scope_iter->parent;
    }
    return scope_iter;
}

std::optional<symbol_id> scope::lookup(const std::string& name)
{
    auto it = symbol_table.find(name);
    if (it != symbol_table.end())
    {
        return it->second;
    }
    else if (parent != nullptr)
    {
        return parent->lookup(name);
    }
    else
    {
        return std::nullopt;
    }
}

std::optional<type_id> scope::lookup_type(const std::string& name)
{
    auto it = type_table.find(name);
    if (it != type_table.end())
    {
        return it->second;
    }
    else if (parent != nullptr)
    {
        return parent->lookup_type(name);
    }
    else
    {
        return std::nullopt;
    }
}
