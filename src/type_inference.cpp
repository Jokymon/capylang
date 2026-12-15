#include "type_inference.hpp"
#include "semantics.hpp"
#include <limits>
#include <ranges>

type_inference::type_inference(diagnostic_bag& diagnostics, context& ctx)
: diagnostic_emitter(diagnostics, diagnostic_phase::type_inference)
, parse_context(ctx)
{
}

void type_inference::infer_types(ast::module& module)
{
    pending_arrays.clear();
    pending_array_indices.clear();
    visit(module);

    // Start by trying to unify as many types as possible
    unify();
    // At this point, we might have types for which we only know that they are
    // numeric but we don't know which numeric type they have. So we assign all
    // of those the default type S32.
    default_unresolved_integer_types();
    // Now we might still have some unresolved types but they should now be
    // resolvable with the default numeric type.
    unify();
}

void type_inference::default_unresolved_integer_types()
{
    const auto default_type = parse_context.intern_primitive(primitive_type::S32);
    for (const auto& constraint : parse_context.constraints)
    {
        // Only integer literals without a contextual type receive a default.
        // Other unresolved types must still be inferred or diagnosed.
        if (const auto* numeric = std::get_if<numeric_constraint>(&constraint);
            numeric != nullptr && !parse_context.is_resolved(numeric->n))
        {
            parse_context.resolve(numeric->n, default_type);
        }
    }
}

void type_inference::unify()
{
    // Repeat until no constraint resolves another type variable. Resolving one
    // variable can make further constraints resolvable (e.g. chains like
    // 'let a = 5; let b = a; b == 7u64').
    // TODO: Ensure all types are resolved after inference and report any
    // remaining unresolved types.
    bool progress = true;
    while (progress)
    {
        progress = false;
        // Array result types depend on their element types. Retry after other
        // constraints make progress, before applying the integer default.
        if (std::erase_if(pending_arrays, [&](auto* array)
                          { return infer_array_type(*array); }) != 0)
        {
            progress = true;
        }
        if (std::erase_if(pending_array_indices, [&](auto* index)
                          { return infer_array_index_type(*index); }) != 0)
        {
            progress = true;
        }
        for (const auto& constraint : parse_context.constraints)
        {
            std::visit(
                [&](const auto& constr)
                {
                    using T = std::decay_t<decltype(constr)>;

                    if constexpr (std::is_same_v<T, equal_constraint>)
                    {
                        if (parse_context.resolve(constr.a, constr.b))
                        {
                            progress = true;
                        }
                    }
                },
                constraint
            );
        }
    }
}

void type_inference::leave(ast::array_initialisation& n)
{
    pending_arrays.push_back(&n);
}

void type_inference::leave(ast::array_index& n)
{
    pending_array_indices.push_back(&n);
}

bool type_inference::infer_array_index_type(ast::array_index& n)
{
    // The array variable may get its type from an initialisation in a later
    // inference pass. Keep the access pending until that type is known.
    const auto base_type = assigned_node_type(*n.array, parse_context);
    if (!parse_context.is_resolved(base_type))
    {
        return false;
    }

    const auto pointed_type = parse_context.derefed_type(base_type);
    if (!pointed_type.has_value() || !parse_context.is_array_type(pointed_type.value()))
    {
        append_error_at(
            n.location.start,
            "Array indexing requires a pointer to an array, but found '" + parse_context.repr(base_type) + "'"
        );
        return true;
    }

    const auto* array = get_type_from_node<array_type>(parse_context.types[to_index(pointed_type.value())]);
    const auto element_type = parse_context.resolved_type(array->element_type);
    if (!parse_context.is_resolved(element_type))
    {
        return false;
    }
    if (parse_context.is_resolved(n.assigned_type) &&
        parse_context.resolved_type(n.assigned_type) != element_type)
    {
        append_error_at(
            n.location.start,
            "Array access has type '" + parse_context.repr(element_type) +
                "', but '" + parse_context.repr(parse_context.resolved_type(n.assigned_type)) + "' is required"
        );
        return true;
    }

    parse_context.resolve(n.assigned_type, element_type);
    n.assigned_type = element_type;
    return true;
}

bool type_inference::infer_array_type(ast::array_initialisation& n)
{
    // Returning false keeps the node pending until its element types are known.
    if (n.elements.empty())
    {
        append_error_at(n.location.start, "Cannot infer the type of an empty array");
        return true;
    }
    if (n.elements.size() > std::numeric_limits<std::uint32_t>::max())
    {
        append_error_at(n.location.start, "Array length exceeds the maximum value of u32");
        return true;
    }

    const auto element_type = assigned_node_type(*n.elements.front(), parse_context);
    if (!parse_context.is_resolved(element_type))
    {
        return false;
    }
    for (const auto& element : n.elements)
    {
        const auto type = assigned_node_type(*element, parse_context);
        if (!parse_context.is_resolved(type))
        {
            return false;
        }
        if (type != element_type)
        {
            append_error_at(
                ast::as_trait<ast::location>(*element).location.start,
                "Cannot infer a common array element type from '" + parse_context.repr(element_type) +
                    "' and '" + parse_context.repr(type) + "'"
            );
            return true;
        }
    }
    if (parse_context.is_primitive_type(element_type, primitive_type::Void))
    {
        append_error_at(n.location.start, "Array elements must produce a value");
        return true;
    }

    const auto array = parse_context.intern(array_type{element_type, static_cast<std::uint32_t>(n.elements.size())});
    const auto pointer = parse_context.intern(pointer_type{array});
    if (parse_context.is_resolved(n.assigned_type) &&
        parse_context.resolved_type(n.assigned_type) != pointer)
    {
        append_error_at(
            n.location.start,
            "Array initialisation has type '" + parse_context.repr(pointer) +
                "', but '" + parse_context.repr(parse_context.resolved_type(n.assigned_type)) + "' is required"
        );
        return true;
    }

    // Keep existing constraints on the placeholder connected, then store the
    // concrete result type on the node for subsequent compiler phases and dumps.
    parse_context.resolve(n.assigned_type, pointer);
    n.assigned_type = pointer;
    return true;
}

void type_inference::leave(ast::function_call& n)
{
    const auto& called_symbol = parse_context.symbol_at(n.symbol_ref);
    if (called_symbol.kind != symbol_kind::function)
    {
        return;
    }

    if (called_symbol.is_intrinsic && called_symbol.name == "len")
    {
        // Do not bind len's generic parameter to the type of its first argument.
        return;
    }

    auto declared_type = parse_context.types[to_index(called_symbol.signature.function_type)];
    auto* declared_function_type = get_type_from_node<function_type>(declared_type);

    for (auto [actual_value, declared_param] : std::views::zip(n.parameter, declared_function_type->parameter_types))
    {
        const auto pointed_type = parse_context.derefed_type(parse_context.resolved_type(declared_param));
        if (pointed_type.has_value())
        {
            const auto* array = get_type_from_node<array_type>(parse_context.types[to_index(pointed_type.value())]);
            if (array != nullptr && !array->length.has_value())
            {
                // Keep the argument's fixed length; compatibility is checked in semantics.
                continue;
            }
        }
        parse_context.constraints.emplace_back(equal_constraint{assigned_node_type(*actual_value, parse_context), declared_param});
    }
}

void type_inference::leave(ast::binary_expression& n)
{
    if (n.operation == operator_type::op_assignment)
    {
        const auto target_type = assigned_node_type(*n.left, parse_context);
        const auto pointed_type = parse_context.derefed_type(parse_context.resolved_type(target_type));
        if (pointed_type.has_value())
        {
            const auto* array = get_type_from_node<array_type>(parse_context.types[to_index(pointed_type.value())]);
            if (array != nullptr && !array->length.has_value())
            {
                // Keep the assigned value's fixed length; compatibility is checked in semantics.
                return;
            }
        }
    }

    switch (n.operation)
    {
        case operator_type::op_plus:
        case operator_type::op_minus:
        case operator_type::op_division:
        case operator_type::op_multiply:
        case operator_type::op_modulus:
        // the shift amount must have the same width as the shifted value
        case operator_type::op_shl:
        case operator_type::op_shr:
            // Arithmetic results share the operand type. This also lets a
            // typed result propagate its type back to both operands.
            parse_context.constraints.emplace_back(
                equal_constraint{
                    n.assigned_type,
                    assigned_node_type(*n.left, parse_context)
                }
            );
            [[fallthrough]];
        // both sides of comparisons must have the same type
        case operator_type::op_equals:
        case operator_type::op_notequals:
        case operator_type::op_lessthan:
        case operator_type::op_lessthan_equal:
        case operator_type::op_greaterthan:
        case operator_type::op_greaterthan_equal:
        // the assigned value gets the type of the target (e.g. 'x = 5')
        case operator_type::op_assignment:
            parse_context.constraints.emplace_back(
                equal_constraint{
                    assigned_node_type(*n.left, parse_context),
                    assigned_node_type(*n.right, parse_context)
                }
            );
            break;
        default:
            break;
    }
}

void type_inference::leave(ast::let_expression& n)
{
    if (!n.init_expression)
    {
        return;
    }

    const auto declared_type = parse_context.symbol_at(n.symbol_ref).symbol_type;
    const auto pointed_type = parse_context.derefed_type(parse_context.resolved_type(declared_type));
    if (pointed_type.has_value())
    {
        const auto* array = get_type_from_node<array_type>(parse_context.types[to_index(pointed_type.value())]);
        if (array != nullptr && !array->length.has_value())
        {
            // Keep the initialiser's fixed length; compatibility is checked in semantics.
            return;
        }
    }
    parse_context.constraints.emplace_back(equal_constraint{declared_type, assigned_node_type(*n.init_expression, parse_context)});
}

void type_inference::enter(ast::function_definition& n)
{
    current_return_type = parse_context.function_return_type(n.function_head.signature.function_type);
}

void type_inference::leave(ast::function_definition& n)
{
    // Normalization turns a trailing value expression into an implicit return
    // after inference, so collect its type constraint here already.
    if (current_return_type.has_value() &&
        !parse_context.is_primitive_type(current_return_type.value(), primitive_type::Void) &&
        !n.code.empty() &&
        !std::holds_alternative<ast::return_expression>(*n.code.back()) &&
        !std::holds_alternative<ast::discard_expression>(*n.code.back()))
    {
        parse_context.constraints.emplace_back(
            equal_constraint{
                current_return_type.value(),
                assigned_node_type(*n.code.back(), parse_context)
            }
        );
    }

    current_return_type.reset();
}

void type_inference::leave(ast::return_expression& n)
{
    if (n.expression && current_return_type.has_value() &&
        !parse_context.is_primitive_type(current_return_type.value(), primitive_type::Void))
    {
        parse_context.constraints.emplace_back(
            equal_constraint{
                current_return_type.value(),
                assigned_node_type(*n.expression, parse_context)
            }
        );
    }
}
