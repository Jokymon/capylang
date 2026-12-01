#pragma once
#include <istream>
#include <string>
#include <vector>
#include "ast.hpp"
#include "diagnostics.hpp"
#include "lexer.hpp"

class parser : private diagnostic_emitter
{
public:
    explicit parser(diagnostic_bag& diagnostics, std::shared_ptr<lexer> l, context& ctx);

    ast::module parse();

private:
    std::shared_ptr<lexer> capy_lexer;
    context& parse_context;
    diagnostic_bag& diagnostics;

    void append_error(const std::string& error_message);

    void create_builtin_types();
    void populate_intrinsics();

    ast::module parse_module();
    void parse_module_body();
    void parse_include();
    void parse_attribute();
    void parse_parameters(function_signature& signature, function_type& func_type);
    void parse_function_signature(function_signature& signature);
    ast::import_definition parse_import_definition();
    ast::global_definition parse_global();
    ast::function_definition parse_function_definition();
    ast::function_head parse_function_head();
    ast::expr parse_expression(int min_precedence = 0);
    ast::expr parse_function_call(source_range name_range, const std::string function_name);
    ast::expr parse_if_expression();
    ast::expr parse_while_expression();
    ast::expr parse_let_expression();
    ast::expr parse_record_definition();
    ast::expr parse_record_initialisation(source_range name_range, const std::string& record_name, bool is_allocated);
    ast::expr parse_array_initialisation(source_range allocate_range);
    ast::expr parse_array_index(ast::expr array);
    ast::expr parse_field_deref(ast::expr object);
    ast::expr parse_primary();
    type_id parse_type_reference();
    ast::expr parse_number();
    ast::expr parse_string();

    void parse_body(std::vector<std::unique_ptr<ast::expr>>& body);

    size_t collect_literal(const std::string& literal);

    std::vector<std::string> collected_attributes;
    scope* current_scope;
    ast::module* current_module;
    symbol_id error_symbol;
};
