#include "parser.h"

#include <stdlib.h>
#include <string.h>

#include "util.h"
#include "common/exit.h"
#include "common/numeric.h"
#include "common/strings.h"

/*
 * ==================================================
 * Macros
 * ==================================================
*/

#define IS_AST_ERR(node) (NULL != (node) && AST_ERROR == (node)->type)


#define parser_err_unimplemented(parser) \
	parser_make_error( \
		(parser), \
		"Branch Unimplemented: " __FILE__ ":" TO_STRING(__LINE__) \
	)


#define parser_err_internal(parser, msg) \
	parser_make_error((parser), "Internal Parser Failure: " msg)


#define parser_err_syntax(parser, msg) \
	parser_make_error((parser), "Syntax Error: " msg)


#define parser_err_numeric_range(parser, msg) \
	parser_make_error((parser), "Numeric Range Error: " msg)


/*
 * ==================================================
 * Typedefs & Prototypes
 * ==================================================
 */

/* Token cursor helpers */

/**
 * \brief           Advances the cursor by pulling the next token from the
 *                  scanner into the parser's current slot
 * \param[in]       parser: The parser whose cursor to advance
 */
static void parser_advance(parser_t* parser);


/**
 * \brief           Tests whether the current token is of the given type
 * \param[in]       parser: The parser to inspect
 * \param[in]       type: The token type to test against
 * \return          Returns true when a current token exists and its type
 *                  matches \p type
 */
static bool parser_check(const parser_t* parser, token_type_t type);


/**
 * \brief           Consumes the current token if it matches the given type
 * \param[in]       parser: The parser to advance on a match
 * \param[in]       type: The token type to test against
 * \return          Returns true and advances the cursor on a match, otherwise
 *                  returns false and leaves the cursor untouched
 */
static bool parser_check_and_advance(parser_t* parser, token_type_t type);


/**
 * \brief           Tests whether the token stream has been exhausted
 * \param[in]       parser: The parser to inspect
 * \return          Returns true at the end-of-stream token, on a scanner error,
 *                  or when no current token exists
 */
static bool parser_is_at_end(const parser_t* parser);


/**
 * \brief           Duplicates the current token's content into a fresh heap
 *                  string
 * \param[in]       parser: The parser whose current token to copy
 * \return          Returns a newly allocated, null-terminated copy of the
 *                  content, or an empty string when the token has no content
 */
static char* parser_dup_current(const parser_t* parser);


/**
 * \brief           Builds an AST_ERROR node for the current position and flags
 *                  the parser as having errored
 * \param[in]       parser: The parser to flag; its current token supplies the
 *                  reported position
 * \param[in]       message: The fallback error message, used unless the current
 *                  token is itself a scanner error carrying its own message
 * \return          Returns a newly allocated AST_ERROR node
 */
static ast_node_t* parser_make_error(parser_t* parser, const char* message);


static ast_node_t* make_bool_conditional_ast(
	uint32_t line,
	uint32_t column,
	bool value
);


static bool ast_program(parser_t* parser, ast_node_t** out);


static bool ast_block(parser_t* parser, ast_node_t** out);


static bool ast_statement(parser_t* parser, ast_node_t** out);


static bool ast_stmt_return(parser_t* parser, ast_node_t** out);


static bool ast_stmt_num_iter(parser_t* parser, ast_node_t** out);


static bool ast_stmt_cond_iter(parser_t* parser, ast_node_t** out);


static bool ast_stmt_comp(parser_t* parser, ast_node_t** out);


static bool ast_stmt_func_call(parser_t* parser, ast_node_t** out);


static bool ast_stmt_var_const_func_def(parser_t* parser, ast_node_t** out);


static bool ast_stmt_const_def_internal(
	parser_t* parser,
	ast_node_t** out,
	uint32_t line,
	uint32_t column,
	bool global
);


static bool ast_stmt_var_local_def_internal(
	parser_t* parser,
	ast_node_t** out
);


static bool ast_stmt_var_def_internal(
	parser_t* parser,
	ast_node_t** out,
	uint32_t line,
	uint32_t column,
	bool global
);


static bool ast_stmt_var_set(parser_t* parser, ast_node_t** out);


static bool ast_stmt_var_unset(parser_t* parser, ast_node_t** out);


static bool ast_stmt_is_set(parser_t* parser, ast_node_t** out);


static bool ast_condition(parser_t* parser, ast_node_t** out);


static bool ast_expr_ident(parser_t* parser, ast_node_t** out);


static bool ast_expr(parser_t* parser, ast_node_t** out);


static bool ast_expr_logi_or(parser_t* parser, ast_node_t** out);


static bool ast_expr_logi_and(parser_t* parser, ast_node_t** out);


static bool ast_expr_equ(parser_t* parser, ast_node_t** out);


static bool ast_expr_comp(parser_t* parser, ast_node_t** out);


static bool ast_expr_add(parser_t* parser, ast_node_t** out);


static bool ast_expr_mult(parser_t* parser, ast_node_t** out);


static bool ast_expr_expo(parser_t* parser, ast_node_t** out);


static bool ast_expr_unary(parser_t* parser, ast_node_t** out);


static bool ast_expr_postfix(parser_t* parser, ast_node_t** out);


static bool ast_expr_primary(parser_t* parser, ast_node_t** out);


static bool ast_func_def_internal(
	parser_t* parser,
	ast_node_t** out,
	uint32_t line,
	uint32_t column,
	bool global
);


static bool ast_func_def_value_internal(
	parser_t* parser,
	ast_node_t** out,
	uint32_t line,
	uint32_t column
);


static bool ast_accessor_member(parser_t* parser, ast_node_t** out);


static bool ast_accessor_index(parser_t* parser, ast_node_t** out);


static bool ast_accessor_call(parser_t* parser, ast_node_t** out);


static bool ast_table_def(parser_t* parser, ast_node_t** out);


static bool ast_table_field(parser_t* parser, ast_node_t** out);


static bool ast_array_def(parser_t* parser, ast_node_t** out);


static bool ast_literal(parser_t* parser, ast_node_t** out);


static bool ast_identifier(parser_t* parser, ast_node_t** out);



/*
 * ==================================================
 * Module Level Variables & Constants
 * ==================================================
 */


/*
 * ==================================================
 * Function Definitions
 * ==================================================
 */

static void parser_advance(parser_t* parser)
{
	parser->current = scanner_read_next(parser->scanner);
}


static bool parser_check(const parser_t* parser, const token_type_t type)
{
	return NULL != parser->current && type == parser->current->type;
}


static bool parser_check_and_advance(parser_t* parser, const token_type_t type)
{
	if (!parser_check(parser, type))
	{
		return false;
	}

	parser_advance(parser);
	return true;
}


static bool parser_is_at_end(const parser_t* parser)
{
	return NULL == parser->current
		|| TOK_EOS == parser->current->type
		|| TOK_ERROR == parser->current->type;
}


static char* parser_dup_current(const parser_t* parser)
{
	const char* content = parser->current->content;

	/* A content-less token still duplicates to a valid empty string */
	size_t contentLength = 0;
	if (NULL != content)
	{
		contentLength = strlen(content);
	}

	const size_t size = contentLength + 1;

	char* copy = malloc(sizeof(char) * size);
	if (NULL == copy)
	{
		tula_exit_err_no_mem();
		UNREACHABLE_RETURN(NULL);
	}

	const char* source = content;
	if (NULL == source)
	{
		source = "";
	}

	str_copy_safe(copy, source, size);

	return copy;
}


static ast_node_t* parser_make_error(parser_t* parser, const char* message)
{
	parser->hadError = true;

	uint32_t line = 0;
	uint32_t column = 0;
	const char* text = message;

	if (NULL != parser->current)
	{
		line = parser->current->line;
		column = parser->current->column;

		/*
		 * When the offending token is itself a scanner error, surface the
		 * scanner's own message rather than the parser's generic one.
		 */
		if (
			TOK_ERROR == parser->current->type
			&& NULL != parser->current->content
		)
		{
			text = parser->current->content;
		}
	}

	return ast_node_new_error(line, column, text);
}


static ast_node_t* parser_make_identifier(parser_t* parser)
{
	ast_node_t* node = ast_node_new(
		AST_IDENTIFIER,
		parser->current->line,
		parser->current->column
	);

	node->as.identifier.name = parser_dup_current(parser);
	parser_advance(parser);

	return node;
}


static ast_node_t* make_bool_conditional_ast(
	const uint32_t line,
	const uint32_t column,
	const bool value
)
{
	ast_node_t* condNode = ast_node_new(AST_CONDITION, line, column);
	ast_node_t* exprNode = ast_node_new(AST_EXPR, line, column);
	ast_node_t* exprPrimaryNode = ast_node_new(AST_EXPR_PRIMARY, line, column);
	ast_node_t* literalNode = ast_node_new(AST_LITERAL, line, column);

	if (value)
	{
		literalNode->as.literal.type = TOK_TRUE;
	}
	else
	{
		literalNode->as.literal.type = TOK_FALSE;
	}

	condNode->as.condition.expression = exprNode;
	exprNode->as.expression.lhs = exprPrimaryNode;
	exprPrimaryNode->as.expressionPrimary.expression = literalNode;

	return condNode;
}


static bool ast_program(parser_t* parser, ast_node_t** out)
{
	uint32_t line = 1;
	uint32_t column = 1;
	if (NULL != parser->current)
	{
		line = parser->current->line;
		column = parser->current->column;
	}


	/* Create / init the output node */
	*out = ast_node_new(AST_PROGRAM, line, column);
	arr_ast_node_init(&(*out)->as.program.statements);


	/* Consume statements */
	bool hadError = false;
	ast_node_t* statement = NULL;
	while (!parser_is_at_end(parser))
	{
		if (ast_statement(parser, &statement))
		{
			arr_ast_node_add(&(*out)->as.program.statements, statement);
			statement = NULL;
			continue;
		}


		if (!IS_AST_ERR(statement))
		{
			statement = parser_err_internal(
				parser,
				"program statements parse failed"
			);
		}

		arr_ast_node_add(&(*out)->as.program.statements, statement);

		hadError = true;

		break;
	}


	/* Ensure we didn't return an internal error */
	if (AST_ERROR == (*out)->type)
	{
		return false;
	}


	/* Surface a trailing scanner error as data in the tree */
	if (!parser->hadError && parser_check(parser, TOK_ERROR))
	{
		arr_ast_node_add(
			&(*out)->as.block.statements,
			parser_err_syntax(parser, "unexpected token.")
		);
	}

	return !hadError;
}


static bool ast_block(parser_t* parser, ast_node_t** out)
{
	/* Find the opening { */
	if (!parser_check(parser, TOK_BRACE_LEFT))
	{
		*out = parser_err_syntax(parser, "expected '{' while parsing block.");

		return false;
	}


	/* Create / init the output node */
	*out = ast_node_new(
		AST_BLOCK,
		parser->current->line,
		parser->current->column
	);
	arr_ast_node_init(&(*out)->as.block.statements);


	/* Consume the { token */
	parser_advance(parser);


	/* Consume statements */
	bool hadError = false;
	ast_node_t* statement = NULL;
	while (!parser_is_at_end(parser))
	{
		if (ast_statement(parser, &statement))
		{
			arr_ast_node_add(&(*out)->as.block.statements, statement);
			statement = NULL;
			continue;
		}

		/*
		 * If the statement ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(statement))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"block statements parse failed"
			);
		}

		hadError = true;

		break;
	}


	/* Ensure we didn't return an internal error */
	if (AST_ERROR == (*out)->type)
	{
		return false;
	}


	/* Surface a trailing scanner error as data in the tree */
	if (!parser->hadError && parser_check(parser, TOK_ERROR))
	{
		arr_ast_node_add(
			&(*out)->as.block.statements,
			parser_err_syntax(parser, "unexpected token.")
		);
	}


	/* Find the closing } */
	if (!parser_check_and_advance(parser, TOK_BRACE_RIGHT))
	{
		ast_node_destroy(*out);

		*out = parser_err_syntax(parser, "expected '}' while parsing block.");

		return false;
	}

	return hadError;
}


static bool ast_statement(parser_t* parser, ast_node_t** out)
{
	/* TODO: Add from EBNF "function_call_statement" */
	ast_node_t* statement = NULL;
	switch (parser->current->type)
	{
		case TOK_BREAK:
		{
			*out = ast_node_new(
				AST_STMT_BREAK,
				parser->current->line,
				parser->current->column
			);

			/* consume the break token */
			parser_advance(parser);

			return true;
		}

		case TOK_CONTINUE:
		{
			*out = ast_node_new(
				AST_STMT_CONTINUE,
				parser->current->line,
				parser->current->column
			);

			/* consume the continue token */
			parser_advance(parser);

			return true;
		}

		case TOK_IS_SET:
		{
			if (ast_stmt_is_set(parser, &statement))
			{
				goto fold_and_exit;
			}

			goto fold_failure_and_exit;
		}

		case TOK_DEFINE:
		{
			if (
				ast_stmt_var_const_func_def(
					parser,
					&statement
				)
			)
			{
				goto fold_and_exit;
			}

			goto fold_failure_and_exit;
		}

		case TOK_SET:
		{
			if (ast_stmt_var_set(parser, &statement))
			{
				goto fold_and_exit;
			}

			goto fold_failure_and_exit;
		}

		case TOK_UNSET:
		{
			if (ast_stmt_var_unset(parser, &statement))
			{
				goto fold_and_exit;
			}

			goto fold_failure_and_exit;
		}

		case TOK_IF:
		{
			if (ast_stmt_comp(parser, &statement))
			{
				goto fold_and_exit;
			}

			goto fold_failure_and_exit;
		}

		case TOK_DO:
		case TOK_WHILE:
		{
			if (ast_stmt_cond_iter(parser, &statement))
			{
				goto fold_and_exit;
			}

			goto fold_failure_and_exit;
		}

		case TOK_FOR:
		{
			if (ast_stmt_num_iter(parser, &statement))
			{
				goto fold_and_exit;
			}

			goto fold_failure_and_exit;
		}

		case TOK_RETURN:
		{
			if (ast_stmt_return(parser, &statement))
			{
				goto fold_and_exit;
			}

			goto fold_failure_and_exit;
		}

		default:
		{
			if (ast_expr(parser, &statement))
			{
				goto fold_and_exit;
			}

			goto fold_failure_and_exit;
		}
	}

fold_and_exit:
	*out = statement;
	return true;


fold_failure_and_exit:
	if (!IS_AST_ERR(statement))
	{
		ast_node_destroy(*out);
		*out = parser_err_internal(parser, "statement parse failed");
	}
	else
	{
		*out = statement;
	}

	return false;
}


static bool ast_stmt_return(parser_t* parser, ast_node_t** out)
{
	/* Find the opening return */
	if (!parser_check(parser, TOK_RETURN))
	{
		*out =  parser_err_internal(
			parser,
			"expected 'return' while parsing return statement"
		);

		return false;
	}


	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;
	*out = ast_node_new(AST_STMT_RETURN, line, column);


	/* consume 'return' */
	parser_advance(parser);


	/* Try to parse an expression */
	if (!ast_expr(parser, &(*out)->as.returnStmt.value))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.returnStmt.value))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"return statement expression parse failed"
			);

			return false;
		}

		(*out)->as.returnStmt.value = NULL;
	}

	return true;
}


static bool ast_stmt_num_iter(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;

	if (!parser_check_and_advance(parser, TOK_FOR))
	{
		*out =  parser_err_internal(
			parser,
			"expected 'for' while parsing numeric iteration statement"
		);

		return false;
	}

	if (!parser_check_and_advance(parser, TOK_PAREN_LEFT))
	{
		*out =  parser_err_internal(
			parser,
			"expected '(' while parsing numeric iteration statement"
		);

		return false;
	}


	/* Init the AST */
	*out = ast_node_new(AST_STMT_NUM_ITER, line, column);


	/* Read the iteration init (local var def) */
	(*out)->as.numericIteration.initialization = NULL;
	if (parser_check(parser, TOK_DEFINE))
	{
		if (
			!ast_stmt_var_local_def_internal(
				parser,
				&(*out)->as.numericIteration.initialization
			)
		)
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR((*out)->as.numericIteration.initialization))
			{
				ast_node_destroy(*out);

				*out = parser_err_internal(
					parser,
					"numeric iteration statement initializer parse failed"
				);

				return false;
			}

			(*out)->as.numericIteration.initialization = NULL;
		}
	}


	/* Require the field separator */
	if (!parser_check_and_advance(parser, TOK_FIELD_SEPARATOR))
	{
		ast_node_destroy(*out);

		*out =  parser_err_internal(
			parser,
			"expected ',' while parsing numeric iteration statement"
		);

		return false;
	}


	/* Read the iteration condition (boolean resolved expression) */
	if (!ast_expr(parser, &(*out)->as.numericIteration.condition))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.numericIteration.condition))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"numeric iteration statement condition parse failed"
			);
		}
		else
		{
			*out = (*out)->as.numericIteration.condition;

			if (
				str_ends_with(
					(*out)->as.error.message,
					"primary expression literal parse failed",
					strlen((*out)->as.error.message),
					39
				)
			)
			{
				ast_node_destroy(*out);

				*out = parser_err_syntax(
					parser,
					"expected expression while parsing "
						"numeric iteration statement"
				);
			}
		}

		return false;
	}


	/* Require the field separator */
	if (!parser_check_and_advance(parser, TOK_FIELD_SEPARATOR))
	{
		ast_node_destroy(*out);

		*out =  parser_err_internal(
			parser,
			"expected ',' while parsing numeric iteration statement"
		);

		return false;
	}


	/* Require the increment */
	const uint32_t incrementLine = parser->current->line;
	const uint32_t incrementColumn = parser->current->column;
	if (parser_check(parser, TOK_SET))
	{
		if (!ast_stmt_var_set(parser, &(*out)->as.numericIteration.increment))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR((*out)->as.numericIteration.increment))
			{
				ast_node_destroy(*out);

				*out = parser_err_internal(
					parser,
					"numeric iteration statement increment (set) parse failed"
				);
			}
			else
			{
				*out = (*out)->as.numericIteration.increment;
			}

			return false;
		}
	}
	else if (parser_check(parser, TOK_IDENT))
	{
		if (!ast_expr_postfix(parser, &(*out)->as.numericIteration.increment))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR((*out)->as.numericIteration.increment))
			{
				ast_node_destroy(*out);

				*out = parser_err_internal(
					parser,
					"numeric iteration statement increment (post) parse failed"
				);
			}
			else
			{
				*out = (*out)->as.numericIteration.increment;
			}

			return false;
		}


		/* Make sure the increment was actually parsed */
		if (
			AST_EXPR_POSTFIX != (*out)->as.numericIteration.increment->type
			/* ReSharper disable once CppRedundantParentheses */
			|| TOK_NONE == (
				(*out)->as.numericIteration.increment->as.expressionPostfix.op
			)
		)
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"numeric iteration statement increment (post) parse failed"
			);

			(*out)->line = incrementLine;
			(*out)->column = incrementColumn;

			return false;
		}
	}
	else if (
		parser_check(parser, TOK_PLUS_PLUS)
		|| parser_check(parser, TOK_MINUS_MINUS)
	)
	{
		if (!ast_expr_unary(parser, &(*out)->as.numericIteration.increment))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR((*out)->as.numericIteration.increment))
			{
				ast_node_destroy(*out);

				*out = parser_err_internal(
					parser,
					"numeric iteration statement increment (pre) parse failed"
				);
			}
			else
			{
				*out = (*out)->as.numericIteration.increment;
			}

			return false;
		}


		/* Make sure the increment was actually parsed */
		if (
			AST_EXPR_UNARY != (*out)->as.numericIteration.increment->type
			|| (
				/* ReSharper disable once CppRedundantParentheses */
				TOK_PLUS_PLUS != (
					(*out)->as.numericIteration.increment->as.expressionUnary.op
				)
				/* ReSharper disable once CppRedundantParentheses */
				&& TOK_MINUS_MINUS != (
					(*out)->as.numericIteration.increment->as.expressionUnary.op
				)
			)
		)
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"numeric iteration statement increment (pre) parse failed"
			);

			(*out)->line = incrementLine;
			(*out)->column = incrementColumn;

			return false;
		}
	}


	/* Read the closing ) */
	if (!parser_check_and_advance(parser, TOK_PAREN_RIGHT))
	{
		ast_node_destroy(*out);

		*out =  parser_err_internal(
			parser,
			"expected ')' while parsing numeric iteration statement"
		);

		return false;
	}


	/* Read the iteration update */
	if (!ast_block(parser, &(*out)->as.numericIteration.block))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.numericIteration.block))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"numeric iteration statement block parse failed"
			);
		}
		else
		{
			*out = (*out)->as.numericIteration.block;
		}

		return false;
	}

	return true;
}


static bool ast_stmt_cond_iter(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;


	/* Read do / while */
	const bool isDoMode = parser_check_and_advance(parser, TOK_DO);
	if (!isDoMode && !parser_check_and_advance(parser, TOK_WHILE))
	{
		*out =  parser_err_internal(
			parser,
			"expected 'while'/'do' while parsing "
				"conditional iteration statement"
		);

		return false;
	}


	/* Init AST */
	*out = ast_node_new(AST_STMT_COND_ITER, line, column);
	(*out)->as.conditionalIteration.doMode = isDoMode;


	/* If in do mode, start with block */
	if (isDoMode)
	{
		goto read_block;
	}


read_condition:
	/* If in do mode, read while */
	if (isDoMode && !parser_check_and_advance(parser, TOK_WHILE))
	{
		ast_node_destroy(*out);

		*out =  parser_err_internal(
			parser,
			"expected 'while' while parsing conditional iteration statement"
		);

		return false;
	}


	/* Read ( */
	if (!parser_check_and_advance(parser, TOK_PAREN_LEFT))
	{
		ast_node_destroy(*out);

		*out =  parser_err_internal(
			parser,
			"expected '(' while parsing conditional iteration statement"
		);

		return false;
	}


	/* Read condition */
	if (!ast_condition(parser, &(*out)->as.conditionalIteration.condition))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.conditionalIteration.condition))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"conditional iteration statement condition parse failed"
			);
		}

		return false;
	}


	/* Read ) */
	if (!parser_check_and_advance(parser, TOK_PAREN_RIGHT))
	{
		ast_node_destroy(*out);

		*out =  parser_err_internal(
			parser,
			"expected ')' while parsing conditional iteration statement"
		);

		return false;
	}


	/* If while mode, parse block, else end */
	if (!isDoMode)
	{
		goto read_block;
	}

	return true;


read_block:
	/* Read block */
	if (!ast_block(parser, &(*out)->as.conditionalIteration.block))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.conditionalIteration.block))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"conditional iteration statement block parse failed"
			);
		}
		else
		{
			*out = (*out)->as.conditionalIteration.block;
		}

		return false;
	}


	/* If do mode, parse block, else end */
	if (isDoMode)
	{
		goto read_condition;
	}

	return true;
}


static bool ast_stmt_comp(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;


	/* Read if */
	if (!parser_check_and_advance(parser, TOK_IF))
	{
		*out = parser_err_internal(
			parser,
			"expected 'if' while parsing comparison statement"
		);

		return false;
	}


	/* Read ( */
	if (!parser_check_and_advance(parser, TOK_PAREN_LEFT))
	{
		*out = parser_err_internal(
			parser,
			"expected '(' while parsing comparison statement"
		);

		return false;
	}


	/* Init the AST */
	*out = ast_node_new(AST_STMT_COMP, line, column);


	/* Read condition resolvable */
	if (!ast_condition(parser, &(*out)->as.comparison.condition))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.comparison.condition))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"comparison statement condition parse failed"
			);
		}

		return false;
	}


	/* Read ) */
	if (!parser_check_and_advance(parser, TOK_PAREN_RIGHT))
	{
		ast_node_destroy(*out);

		*out = parser_err_internal(
			parser,
			"expected ')' while parsing comparison statement"
		);

		return false;
	}


	/* Read block */
	if (!ast_block(parser, &(*out)->as.comparison.block))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.comparison.block))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"comparison statement block parse failed"
			);
		}
		else
		{
			*out = (*out)->as.comparison.block;
		}

		return false;
	}


	/* Check for else */
	(*out)->as.comparison.elseNode = NULL;

	if (!parser_check_and_advance(parser, TOK_ELSE))
	{
		return true;
	}


	/* If has else and followed by if, parse comparison statement */
	if (parser_check(parser, TOK_IF))
	{
		if (!ast_stmt_comp(parser, &(*out)->as.comparison.elseNode))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR((*out)->as.comparison.elseNode))
			{
				ast_node_destroy(*out);

				*out = parser_err_internal(
					parser,
					"comparison statement else node parse failed"
				);
			}

			return false;
		}

		return true;
	}


	/*
	 * If has else and not followed by if, parse block (stored in a
	 * comparison statement AST with condition true)
	 */
	(*out)->as.comparison.elseNode = ast_node_new(
		AST_STMT_COMP,
		parser->current->line,
		parser->current->column
	);

	ast_node_t** elseNode = &(*out)->as.comparison.elseNode;

	(*elseNode)->as.comparison.elseNode = NULL;
	(*elseNode)->as.comparison.condition = make_bool_conditional_ast(
		parser->current->line,
		parser->current->column,
		true
	);

	if (!ast_block(parser, &(*elseNode)->as.comparison.block))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*elseNode)->as.comparison.block))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"comparison statement else block parse failed"
			);
		}
		else
		{
			/* TODO: Check if not destroying *out here is a leak */
			*out = (*elseNode)->as.comparison.block;
		}

		return false;
	}

	return true;
}


static bool ast_stmt_func_call(parser_t* parser, ast_node_t** out)
{
	/* TODO: Implement */
	*out = parser_err_unimplemented(parser);
	return false;
}


static bool ast_stmt_var_const_func_def(parser_t* parser, ast_node_t** out)
{
	/* Find the opening define */
	if (!parser_check(parser, TOK_DEFINE))
	{
		*out = parser_err_internal(
			parser,
			"expected 'define' while parsing "
				"variable/constant/function definition statement"
		);

		return false;
	}


	/* Store the statement line and column at the start */
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;


	/* consume 'define' */
	parser_advance(parser);


	/* Determine if this is a global or not */
	const bool isGlobal = parser_check_and_advance(parser, TOK_GLOBAL);


	/* Check if this is a constant */
	if (parser_check_and_advance(parser, TOK_CONSTANT))
	{
		return ast_stmt_const_def_internal(parser, out, line, column, isGlobal);
	}


	/* Check if this is a variable */
	if (parser_check_and_advance(parser, TOK_VARIABLE))
	{
		return ast_stmt_var_def_internal(parser, out, line, column, isGlobal);
	}


	/* Check if this is a function */
	if (parser_check_and_advance(parser, TOK_FUNC))
	{
		return ast_func_def_internal(parser, out, line, column, isGlobal);
	}


	*out = parser_err_syntax(parser, "unexpected token.");
	return false;
}


static bool ast_stmt_const_def_internal(
	parser_t* parser,
	ast_node_t** out,
	const uint32_t line,
	const uint32_t column,
	const bool global
)
{
	*out = ast_node_new(AST_STMT_CONST_DEF, line, column);
	(*out)->as.constantDef.isGlobal = global;


	/* Get the identifier */
	if (!ast_identifier(parser, &(*out)->as.constantDef.identifier))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.constantDef.identifier))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"constant definition statement identifier parse failed"
			);
		}

		return false;
	}


	/* Expect a = */
	if (!parser_check_and_advance(parser, TOK_EQUAL))
	{
		(*out)->as.constantDef.expression = parser_err_syntax(
			parser,
			"expected '=' while parsing constant definition."
		);

		return false;
	}


	/* Get the expression */
	if (!ast_expr(parser, &(*out)->as.constantDef.expression))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.constantDef.expression))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"constant definition statement expression parse failed"
			);
		}

		return false;
	}

	return true;
}


static bool ast_stmt_var_local_def_internal(
	parser_t* parser,
	ast_node_t** out
)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;


	/* Find the opening define */
	if (!parser_check_and_advance(parser, TOK_DEFINE))
	{
		*out = parser_err_internal(
			parser,
			"expected 'define' while parsing "
				"local variable definition statement"
		);

		return false;
	}


	/* Find the var */
	if (!parser_check_and_advance(parser, TOK_VARIABLE))
	{
		*out = parser_err_internal(
			parser,
			"expected 'variable'/'var' while parsing "
				"local variable definition statement"
		);

		return false;
	}


	*out = ast_node_new(AST_STMT_VAR_DEF, line, column);
	(*out)->as.variableDef.isGlobal = false;


	/* Get the identifier */
	if (!ast_identifier(parser, &(*out)->as.variableDef.identifier))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.variableDef.identifier))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"local variable definition statement identifier parse failed"
			);
		}

		return false;
	}


	/* Check for a = */
	if (!parser_check(parser, TOK_EQUAL))
	{
		(*out)->as.variableDef.expression = NULL;
		return true;
	}


	/* consume '=' */
	parser_advance(parser);


	/* Get the expression */
	if (!ast_expr(parser, &(*out)->as.variableDef.expression))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.variableDef.expression))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"local variable definition statement expression parse failed"
			);
		}

		return false;
	}

	return true;
}


static bool ast_stmt_var_def_internal(
	parser_t* parser,
	ast_node_t** out,
	const uint32_t line,
	const uint32_t column,
	const bool global
)
{
	*out = ast_node_new(AST_STMT_VAR_DEF, line, column);
	(*out)->as.variableDef.isGlobal = global;


	/* Get the identifier */
	if (!ast_identifier(parser, &(*out)->as.variableDef.identifier))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.variableDef.identifier))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"variable definition statement identifier parse failed"
			);
		}
		else
		{
			*out = (*out)->as.variableDef.identifier;
		}

		return false;
	}


	/* Check for a = */
	if (!parser_check(parser, TOK_EQUAL))
	{
		(*out)->as.variableDef.expression = NULL;
		return true;
	}


	/* consume '=' */
	parser_advance(parser);


	/* Get the expression */
	if (!ast_expr(parser, &(*out)->as.variableDef.expression))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		/* TODO: Improve error checking, depth included */
		if (!IS_AST_ERR((*out)->as.variableDef.expression))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"variable definition statement expression parse failed"
			);
		}
		else
		{
			*out = (*out)->as.variableDef.expression;
		}

		return false;
	}

	return true;
}


static bool ast_stmt_var_set(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;

	/* Find the opening set */
	if (!parser_check_and_advance(parser, TOK_SET))
	{
		*out = parser_err_internal(
			parser,
			"expected 'set' while parsing variable set statement"
		);

		return false;
	}

	/* Check for the global keyword */
	const bool isGlobal = parser_check_and_advance(parser, TOK_GLOBAL);


	/* Find the following var */
	if (!parser_check_and_advance(parser, TOK_VARIABLE))
	{
		*out = parser_err_syntax(
			parser,
			"expected 'variable'/'var' while parsing variable set statement"
		);

		return false;
	}


	/* Make the node */
	*out = ast_node_new(AST_STMT_VAR_SET, line, column);
	(*out)->as.variableSet.isGlobal = isGlobal;


	/* Find the identifier */
	if (!ast_identifier(parser, &(*out)->as.variableSet.identifier))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.variableSet.identifier))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"variable set statement identifier parse failed"
			);
		}

		return false;
	}


	/* Find the = */
	if (!parser_check_and_advance(parser, TOK_EQUAL))
	{
		ast_node_destroy(*out);

		*out = parser_err_syntax(
			parser,
			"expected '=' while parsing variable set statement"
		);

		return false;
	}


	/* Find the expression */
	if (!ast_expr(parser, &(*out)->as.variableSet.expression))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.variableSet.expression))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"variable set statement expression parse failed"
			);
		}

		return false;
	}

	return true;
}


static bool ast_stmt_var_unset(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;


	/* Find the opening define */
	if (!parser_check_and_advance(parser, TOK_UNSET))
	{
		*out = parser_err_internal(
			parser,
			"expected 'unset' while parsing variable unset definition statement"
		);

		return false;
	}


	/* Init the AST */
	*out = ast_node_new(AST_STMT_VAR_UNSET, line, column);
	(*out)->as.variableUnset.isGlobal = parser_check_and_advance(
		parser,
		TOK_GLOBAL
		);


	/* Find the var keywork */
	if (!parser_check_and_advance(parser, TOK_VARIABLE))
	{
		ast_node_destroy(*out);

		*out = parser_err_internal(
			parser,
			"expected 'variable'/'var' while parsing "
				"variable unset definition statement"
		);

		return false;
	}


	/* Parse the identifier */
	if (!ast_identifier(parser, &(*out)->as.variableUnset.identifier))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.variableUnset.identifier))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"variable unset statement identifier parse failed"
			);
		}

		return false;
	}

	return true;
}


static bool ast_stmt_is_set(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;


	/* Read isSet */
	if (!parser_check_and_advance(parser, TOK_IS_SET))
	{
		*out = parser_err_internal(
			parser,
			"expected 'isSet' while parsing variable is set statement"
		);

		return false;
	}


	/* Read ( */
	if (!parser_check_and_advance(parser, TOK_PAREN_LEFT))
	{
		*out = parser_err_internal(
			parser,
			"expected '(' while parsing variable is set statement"
		);

		return false;
	}


	/* Init the AST */
	*out = ast_node_new(AST_STMT_IS_SET, line, column);


	/* Read identifier */
	if (!ast_expr_ident(parser, &(*out)->as.isSet.identifier))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.isSet.identifier))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"is set statement identifier parse failed"
			);
		}
		else
		{
			*out = (*out)->as.isSet.identifier;
		}

		return false;
	}


	/* Read ) */
	if (!parser_check_and_advance(parser, TOK_PAREN_RIGHT))
	{
		*out = parser_err_internal(
			parser,
			"expected ')' while parsing variable is set statement"
		);

		return false;
	}

	return true;
}


static bool ast_condition(parser_t* parser, ast_node_t** out)
{
	return ast_expr(parser, out);
}


static bool ast_expr_ident(parser_t* parser, ast_node_t** out)
{
    *out = ast_node_new(
        AST_EXPR_IDENT,
        parser->current->line,
        parser->current->column
    );

    arr_ast_node_init(&(*out)->as.expressionIdentifier.accessors);


    /* Handle the identifier */
    if (!ast_identifier(parser, &(*out)->as.expressionIdentifier.identifier))
    {
        /*
         * If the parsed ast is not an error but failed, this ast
         * becomes an error
         */
        if (!IS_AST_ERR((*out)->as.expressionIdentifier.identifier))
        {
            ast_node_destroy(*out);

            *out = parser_err_internal(
                parser,
                "expression identifier parse failed"
            );
        }

        return false;
    }


    /*
     * Handle any member/index accessors. A call accessor is intentionally not
     * consumed here: expression_identifier is the assignable-location form used
     * by pre/post inc-dec and isSet, and a call yields a value, not a location.
     */
    while (true)
    {
        ast_node_t* accessor = NULL;
        bool accessorParseStatus;

        if (parser_check(parser, TOK_DOT))
        {
            accessorParseStatus = ast_accessor_member(parser, &accessor);
        }
        else if (parser_check(parser, TOK_BRACKET_LEFT))
        {
            accessorParseStatus = ast_accessor_index(parser, &accessor);
        }
        else
        {
            break;
        }


        /* Handle accessor parse failure */
        if (!accessorParseStatus)
        {
            /*
             * If the parsed ast is not an error but failed, this ast
             * becomes an error
             */
			if (!IS_AST_ERR(accessor))
            {
                ast_node_destroy(*out);

                *out = parser_err_internal(
                    parser,
                    "expression identifier accessor parse failed"
                );
	        }
			else
	        {
                ast_node_destroy(*out);

                *out = accessor;
	        }

		    return false;
		}


        arr_ast_node_add(&(*out)->as.expressionIdentifier.accessors, accessor);
    }

    return true;
  }


static bool ast_expr(parser_t* parser, ast_node_t** out)
{
	*out = ast_node_new(
		AST_EXPR,
		parser->current->line,
		parser->current->column
	);


	/* Handle left hand side */
	if (!ast_expr_logi_or(parser, &(*out)->as.expression.lhs))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.expression.lhs))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"expression left-hand side parse failed"
			);
		}
		else
		{
			*out = (*out)->as.expression.lhs;
		}

		return false;
	}

	return true;
}


static bool ast_expr_logi_or(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;

	/* Handle left hand side (one tighter operand) */
	ast_node_t* lhs = NULL;
	if (!ast_expr_logi_and(parser, &lhs))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(lhs))
		{
			ast_node_destroy(lhs);

			*out = parser_err_internal(
				parser,
				"logical or expression left-hand side parse failed"
			);
		}
		else
		{
			*out = lhs;
		}

		return false;
	}


	/* As long as we can keep going, fold left */
	while (true)
	{
		if (!parser_check_and_advance(parser, TOK_OR))
		{
			break;
		}


		/* Handle right hand side (another tighter operand) */
		ast_node_t* rhs = NULL;
		if (!ast_expr_logi_and(parser, &rhs))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR(rhs))
			{
				ast_node_destroy(lhs);
				ast_node_destroy(rhs);

				*out = parser_err_internal(
					parser,
					"logical or expression right-hand side parse failed"
				);
			}
			else
			{
				*out = rhs;
			}

			return false;
		}


		/* fold the accumulated tree */
		ast_node_t* foldedNode = ast_node_new(AST_EXPR_LOGI_OR, line, column);
		foldedNode->as.expressionLogicalOr.lhs = lhs;
		foldedNode->as.expressionLogicalOr.rhs = rhs;

		lhs = foldedNode;
	}


	*out = lhs;

	return true;
}


static bool ast_expr_logi_and(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;

	/* Handle left hand side (one tighter operand) */
	ast_node_t* lhs = NULL;
	if (!ast_expr_equ(parser, &lhs))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(lhs))
		{
			ast_node_destroy(lhs);

			*out = parser_err_internal(
				parser,
				"logical and expression left-hand side parse failed"
			);
		}
		else
		{
			*out = lhs;
		}

		return false;
	}


	/* As long as we can keep going, fold left */
	while (true)
	{
		if (!parser_check_and_advance(parser, TOK_AND))
		{
			break;
		}


		/* Handle right hand side (another tighter operand) */
		ast_node_t* rhs = NULL;
		if (!ast_expr_equ(parser, &rhs))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR(rhs))
			{
				ast_node_destroy(lhs);
				ast_node_destroy(rhs);

				*out = parser_err_internal(
					parser,
					"logical and expression right-hand side parse failed"
				);
			}
			else
			{
				*out = rhs;
			}

			return false;
		}


		/* fold the accumulated tree */
		ast_node_t* foldedNode = ast_node_new(AST_EXPR_LOGI_AND, line, column);
		foldedNode->as.expressionLogicalAnd.lhs = lhs;
		foldedNode->as.expressionLogicalAnd.rhs = rhs;

		lhs = foldedNode;
	}


	*out = lhs;

	return true;
}


static bool ast_expr_equ(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;

	/* Handle left hand side (one tighter operand) */
	ast_node_t* lhs = NULL;
	if (!ast_expr_comp(parser, &lhs))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(lhs))
		{
			ast_node_destroy(lhs);

			*out = parser_err_internal(
				parser,
				"equality expression left-hand side parse failed"
			);
		}
		else
		{
			*out = lhs;
		}

		return false;
	}


	/* As long as we can keep going, fold left */
	while (true)
	{
		token_type_t op = TOK_NONE;
		if (parser_check_and_advance(parser, TOK_EQUAL_EQUAL))
		{
			op = TOK_EQUAL_EQUAL;
		}
		else if (parser_check_and_advance(parser, TOK_EXCLAM_EQUAL))
		{
			op = TOK_EXCLAM_EQUAL;
		}
		else
		{
			break;
		}


		/* Handle right hand side (another tighter operand) */
		ast_node_t* rhs = NULL;
		if (!ast_expr_comp(parser, &rhs))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR(rhs))
			{
				ast_node_destroy(lhs);
				ast_node_destroy(rhs);

				*out = parser_err_internal(
					parser,
					"equality expression right-hand side parse failed"
				);
			}
			else
			{
				*out = rhs;
			}

			return false;
		}


		/* fold the accumulated tree */
		ast_node_t* foldedNode = ast_node_new(AST_EXPR_EQU, line, column);
		foldedNode->as.expressionEquality.lhs = lhs;
		foldedNode->as.expressionEquality.op = op;
		foldedNode->as.expressionEquality.rhs = rhs;

		lhs = foldedNode;
	}


	*out = lhs;

	return true;
}


static bool ast_expr_comp(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;

	/* Handle left hand side (one tighter operand) */
	ast_node_t* lhs = NULL;
	if (!ast_expr_add(parser, &lhs))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(lhs))
		{
			ast_node_destroy(lhs);

			*out = parser_err_internal(
				parser,
				"comparison expression left-hand side parse failed"
			);
		}
		else
		{
			*out = lhs;
		}

		return false;
	}


	/* As long as we can keep going, fold left */
	while (true)
	{
		token_type_t op = TOK_NONE;
		if (parser_check_and_advance(parser, TOK_GREATER_THAN))
		{
			op = TOK_GREATER_THAN;
		}
		else if (parser_check_and_advance(parser, TOK_LESS_THAN))
		{
			op = TOK_LESS_THAN;
		}
		else if (parser_check_and_advance(parser, TOK_GT_EQUAL))
		{
			op = TOK_GT_EQUAL;
		}
		else if (parser_check_and_advance(parser, TOK_LT_EQUAL))
		{
			op = TOK_LT_EQUAL;
		}
		else
		{
			break;
		}


		/* Handle right hand side (another tighter operand) */
		ast_node_t* rhs = NULL;
		if (!ast_expr_add(parser, &rhs))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR(rhs))
			{
				ast_node_destroy(lhs);
				ast_node_destroy(rhs);

				*out = parser_err_internal(
					parser,
					"comparison expression right-hand side parse failed"
				);
			}
			else
			{
				*out = rhs;
			}

			return false;
		}


		/* fold the accumulated tree */
		ast_node_t* foldedNode = ast_node_new(AST_EXPR_COMP, line, column);
		foldedNode->as.expressionComparison.lhs = lhs;
		foldedNode->as.expressionComparison.op = op;
		foldedNode->as.expressionComparison.rhs = rhs;

		lhs = foldedNode;
	}


	*out = lhs;

	return true;
}


static bool ast_expr_add(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;

	/* Handle left hand side (one tighter operand) */
	ast_node_t* lhs = NULL;
	if (!ast_expr_mult(parser, &lhs))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(lhs))
		{
			ast_node_destroy(lhs);

			*out = parser_err_internal(
				parser,
				"additive expression left-hand side parse failed"
			);
		}
		else
		{
			*out = lhs;
		}

		return false;
	}


	/* As long as we can keep going, fold left */
	while (true)
	{
		token_type_t op = TOK_NONE;
		if (parser_check_and_advance(parser, TOK_PLUS))
		{
			op = TOK_PLUS;
		}
		else if (parser_check_and_advance(parser, TOK_MINUS))
		{
			op = TOK_MINUS;
		}
		else
		{
			break;
		}


		/* Handle right hand side (another tighter operand) */
		ast_node_t* rhs = NULL;
		if (!ast_expr_mult(parser, &rhs))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR(rhs))
			{
				ast_node_destroy(lhs);
				ast_node_destroy(rhs);

				*out = parser_err_internal(
					parser,
					"additive expression right-hand side parse failed"
				);
			}
			else
			{
				*out = rhs;
			}

			return false;
		}


		/* fold the accumulated tree */
		ast_node_t* foldedNode = ast_node_new(AST_EXPR_ADD, line, column);
		foldedNode->as.expressionAdditive.lhs = lhs;
		foldedNode->as.expressionAdditive.op = op;
		foldedNode->as.expressionAdditive.rhs = rhs;

		lhs = foldedNode;
	}


	*out = lhs;

	return true;
}


static bool ast_expr_mult(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;

	/* Handle left hand side (one tighter operand) */
	ast_node_t* lhs = NULL;
	if (!ast_expr_expo(parser, &lhs))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(lhs))
		{
			ast_node_destroy(lhs);

			*out = parser_err_internal(
				parser,
				"multiplicative expression left-hand side parse failed"
			);
		}
		else
		{
			*out = lhs;
		}

		return false;
	}


	/* As long as we can keep going, fold left */
	while (true)
	{
		token_type_t op = TOK_NONE;
		if (parser_check_and_advance(parser, TOK_STAR))
		{
			op = TOK_STAR;
		}
		else if (parser_check_and_advance(parser, TOK_SLASH_FWD))
		{
			op = TOK_SLASH_FWD;
		}
		else if (parser_check_and_advance(parser, TOK_PERCENT))
		{
			op = TOK_PERCENT;
		}
		else
		{
			break;
		}


		/* Handle right hand side (another tighter operand) */
		ast_node_t* rhs = NULL;
		if (!ast_expr_expo(parser, &rhs))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR(rhs))
			{
				ast_node_destroy(lhs);
				ast_node_destroy(rhs);

				*out = parser_err_internal(
					parser,
					"multiplicative expression right-hand side parse failed"
				);
			}
			else
			{
				*out = rhs;
			}

			return false;
		}


		/* fold the accumulated tree */
		ast_node_t* foldedNode = ast_node_new(AST_EXPR_MULT, line, column);
		foldedNode->as.expressionMultiplicative.lhs = lhs;
		foldedNode->as.expressionMultiplicative.op = op;
		foldedNode->as.expressionMultiplicative.rhs = rhs;

		lhs = foldedNode;
	}


	*out = lhs;

	return true;
}


static bool ast_expr_expo(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;

	/* Handle left hand side */
	ast_node_t* lhs = NULL;
	if (!ast_expr_unary(parser, &lhs))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(lhs))
		{
			ast_node_destroy(lhs);

			*out = parser_err_internal(
				parser,
				"exponent expression left-hand side parse failed"
			);
		}
		else
		{
			*out = lhs;
		}

		return false;
	}

	/* As long as we can keep going, fold left */
	while (true)
	{
		if (!parser_check_and_advance(parser, TOK_CARET))
		{
			break;
		}


		/* Handle right hand side (same operand) */
		ast_node_t* rhs = NULL;
		if (!ast_expr_expo(parser, &rhs))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR(rhs))
			{
				ast_node_destroy(lhs);
				ast_node_destroy(rhs);

				*out = parser_err_internal(
					parser,
					"exponent expression right-hand side parse failed"
				);
			}
			else
			{
				*out = rhs;
			}

			return false;
		}


		/* fold the accumulated tree */
		ast_node_t* foldedNode = ast_node_new(AST_EXPR_EXPO, line, column);
		foldedNode->as.expressionExponent.lhs = lhs;
		foldedNode->as.expressionExponent.rhs = rhs;

		lhs = foldedNode;
	}


	*out = lhs;

	return true;
}


static bool ast_expr_unary(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;

	ast_node_t* rhs = NULL;
	while (true)
	{
		token_type_t op = TOK_NONE;
		if (parser_check_and_advance(parser, TOK_NOT))
		{
			op = TOK_NOT;
		}
		else if (parser_check_and_advance(parser, TOK_PLUS_PLUS))
		{
			op = TOK_PLUS_PLUS;
		}
		else if (parser_check_and_advance(parser, TOK_MINUS_MINUS))
		{
			op = TOK_MINUS_MINUS;
		}
		else
		{
			break;
		}


		ast_node_t* nextRhs = NULL;
		bool astParseStatus = false;
		switch (op)
		{
			case TOK_NOT:
			{
				astParseStatus = ast_expr_unary(parser, &nextRhs);
				break;
			}

			case TOK_MINUS_MINUS:
			case TOK_PLUS_PLUS:
			{
				astParseStatus = ast_expr_ident(parser, &nextRhs);
				break;
			}

			UNREACHABLE_DEFAULT(break);
		}

		if (!astParseStatus)
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR(nextRhs))
			{
				ast_node_destroy(rhs);
				ast_node_destroy(nextRhs);

				*out = parser_err_internal(
					parser,
					"unary expression right-hand side parse failed"
				);
			}
			else
			{
				*out = rhs;
			}

			return false;
		}



		/* fold the accumulated tree */
		ast_node_t* foldedNode = ast_node_new(AST_EXPR_UNARY, line, column);
		foldedNode->as.expressionUnary.op = op;
		foldedNode->as.expressionUnary.rhs = nextRhs;

		rhs = foldedNode;
	}

	if (NULL == rhs)
	{
		if (!ast_expr_postfix(parser, &rhs))
		{
			/*
			 * BUG: `*out` is still the caller's NULL-initialized local here
			 * (this function has not assigned it yet on this branch), so
			 * `(*out)->as.expressionUnary.rhs` is a NULL-pointer
			 * dereference. Repro: any expression parse failure that is not
			 * prefixed by "not"/"++"/"--" crashes the process instead of
			 * producing an AST_ERROR, e.g. `f()` (empty call args), a bare
			 * `return` at end of block, `[1, 2, 3]` / `{ }` (unimplemented
			 * array/table literals), or an out-of-range integer literal
			 * like `999b`. This should presumably read/check `rhs` (the
			 * value ast_expr_postfix just failed to populate), not `*out`.
			 */
			if (!IS_AST_ERR(rhs))
			{
				*out = parser_err_internal(
					parser,
					"unary expression right-hand side parse failed"
				);
			}
			else
			{
				*out = rhs;
			}

			return false;
		}
	}


	*out = rhs;

	return true;
}


static bool ast_expr_postfix(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;

	/* Handle the base operand (one tighter operand) */
	const bool startsWithIdent = parser_check(parser, TOK_IDENT);

	
	ast_node_t* lhs = NULL;
	bool lhsParseStatus;
	if (startsWithIdent)
	{

		lhsParseStatus = ast_expr_ident(parser, &lhs);
	}
	else
	{
		lhsParseStatus = ast_expr_primary(parser, &lhs);
	}

	if (!lhsParseStatus)
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(lhs))
		{
			ast_node_destroy(lhs);

			*out = parser_err_internal(
				parser,
				"postfix expression left-hand side parse failed"
			);
		}
		else
		{
			*out = lhs;
		}

		return false;
	}


	/* A post-in(de)crement only targets a variable, field, or index */
	if (
		parser_check(parser, TOK_PLUS_PLUS)
		|| parser_check(parser, TOK_MINUS_MINUS)
	)
	{
		if (!startsWithIdent)
		{
			ast_node_destroy(lhs);

			*out = parser_err_syntax(
				parser,
				"expected a variable, field, or index while parsing "
					"increment/decrement expression."
			);

			return false;
		}

		ast_node_t* node = ast_node_new(AST_EXPR_POSTFIX, line, column);
		node->as.expressionPostfix.lhs = lhs;
		node->as.expressionPostfix.op = TOK_NONE;
		arr_ast_node_init(&node->as.expressionPostfix.accessors);

		if (parser_check_and_advance(parser, TOK_PLUS_PLUS))
		{
			node->as.expressionPostfix.op = TOK_PLUS_PLUS;
		}
		else if (parser_check_and_advance(parser, TOK_MINUS_MINUS))
		{
			node->as.expressionPostfix.op = TOK_MINUS_MINUS;
		}

		*out = node;

		return true;
	}


	/* No accessors follow, so this tier adds nothing -> collapse it out */
	if (
		!parser_check(parser, TOK_DOT)
		&& !parser_check(parser, TOK_BRACKET_LEFT)
		&& !parser_check(parser, TOK_PAREN_LEFT)
	)
	{
		*out = lhs;

		return true;
	}


	/* Trailing accessors are present, so a postfix node is needed */
	ast_node_t* node = ast_node_new(AST_EXPR_POSTFIX, line, column);
	node->as.expressionPostfix.lhs = lhs;
	node->as.expressionPostfix.op = TOK_NONE;
	arr_ast_node_init(&node->as.expressionPostfix.accessors);


	/* As long as we can keep going, collect trailing accessors */
	while (true)
    {
        ast_node_t* accessor = NULL;
        bool accessorParseStatus;

        if (parser_check(parser, TOK_DOT))
        {
        	accessorParseStatus = ast_accessor_member(parser, &accessor);
        }
        else if (parser_check(parser, TOK_BRACKET_LEFT))
        {
        	accessorParseStatus = ast_accessor_index(parser, &accessor);
        }
        else if (parser_check(parser, TOK_PAREN_LEFT))
        {
        	accessorParseStatus = ast_accessor_call(parser, &accessor);
        }
        else
        {
        	break;
        }


    	/* Handle accessor parse failure */
        if (!accessorParseStatus)
        {
            /*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
            if (!IS_AST_ERR(accessor))
            {
                ast_node_destroy(node);
                ast_node_destroy(accessor);

            	*out = parser_err_internal(
					parser,
					"postfix expression accessor parse failed"
				);
            }
            else
            {
            	ast_node_destroy(node);

            	*out = accessor;
            }

        	return false;
        }

    	arr_ast_node_add(&node->as.expressionPostfix.accessors, accessor);
    }


	/* A value chain ending in a call cannot be in(de)cremented (f()++) */
	if (
		parser_check(parser, TOK_PLUS_PLUS)
		|| parser_check(parser, TOK_MINUS_MINUS)
	)
	{
		ast_node_destroy(node);

		*out = parser_err_syntax(
			parser,
			"expected a variable, field, or index while parsing "
				"increment/decrement expression."
		);

		return false;
	}


	*out = node;

	return true;
}


static bool ast_expr_primary(parser_t* parser, ast_node_t** out)
{
	*out = ast_node_new(
		AST_EXPR_PRIMARY,
		parser->current->line,
		parser->current->column
	);

	/* Handle grouping */
	if (parser_check_and_advance(parser, TOK_PAREN_LEFT))
	{
		if (!ast_expr(parser, &(*out)->as.expressionPrimary.expression))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR((*out)->as.expressionPrimary.expression))
			{
				ast_node_destroy(*out);

				*out = parser_err_internal(
					parser,
					"primary expression grouping expression parse failed"
				);
			}
			else
			{
				*out = (*out)->as.expressionPrimary.expression;
			}

			return false;
		}


		/* Check for the closing ')' */
		if (!parser_check_and_advance(parser, TOK_PAREN_RIGHT))
		{
			ast_node_destroy(*out);

			*out = parser_err_syntax(
				parser,
				"expected ')' while parsing expression grouping."
			);

			return false;
		}

		return true;
	}


	/* Handle table definition */
	if (parser_check(parser, TOK_BRACE_LEFT))
	{
		if (!ast_table_def(parser, &(*out)->as.expressionPrimary.expression))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR((*out)->as.expressionPrimary.expression))
			{
				ast_node_destroy(*out);

				*out = parser_err_internal(
					parser,
					"primary expression table definition parse failed"
				);
			}
			else
			{
				*out = (*out)->as.expressionPrimary.expression;
			}

			return false;
		}

		return true;
	}


	/* Handle array definition */
	if (parser_check(parser, TOK_BRACKET_LEFT))
	{
		if (!ast_array_def(parser, &(*out)->as.expressionPrimary.expression))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR((*out)->as.expressionPrimary.expression))
			{
				ast_node_destroy(*out);

				*out = parser_err_internal(
					parser,
					"primary expression array definition parse failed"
				);
			}
			else
			{
				*out = (*out)->as.expressionPrimary.expression;
			}

			return false;
		}

		return true;
	}


	/* Handle function definition value */
	if (parser_check(parser, TOK_FUNC))
	{
		const uint32_t funcDefValueLine = parser->current->line;
		const uint32_t funcDefValueColumn = parser->current->column;
		parser_advance(parser);

		if (
			!ast_func_def_value_internal(
				parser,
				&(*out)->as.expressionPrimary.expression,
				funcDefValueLine,
				funcDefValueColumn
			)
		)
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR((*out)->as.expressionPrimary.expression))
			{
				ast_node_destroy(*out);

				*out = parser_err_internal(
					parser,
					"primary expression function definition value parse failed"
				);
			}
			else
			{
				*out = (*out)->as.expressionPrimary.expression;
			}

			return false;
		}

		return true;
	}


	/* Handle isSet expression */
	if (parser_check(parser, TOK_IS_SET))
	{
		if (!ast_stmt_is_set(parser, &(*out)->as.expressionPrimary.expression))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR((*out)->as.expressionPrimary.expression))
			{
				ast_node_destroy(*out);

				*out = parser_err_internal(
					parser,
					"primary expression isSet statement parse failed"
				);
			}
			else
			{
				*out = (*out)->as.expressionPrimary.expression;
			}

			return false;
		}

		return true;
	}


	/* Handle identifier */
	if (parser_check(parser, TOK_IDENT))
	{
		if (!ast_identifier(parser, &(*out)->as.expressionPrimary.expression))
		{
			/*
			 * If the parsed ast is not an error but failed, this ast
			 * becomes an error
			 */
			if (!IS_AST_ERR((*out)->as.expressionPrimary.expression))
			{
				ast_node_destroy(*out);

				*out = parser_err_internal(
					parser,
					"primary expression identifier parse failed"
				);
			}
			else
			{
				*out = (*out)->as.expressionPrimary.expression;
			}

			return false;
		}

		return true;
	}


	/* Handle literal */
	if (!ast_literal(parser, &(*out)->as.expressionPrimary.expression))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.expressionPrimary.expression))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"primary expression literal parse failed"
			);
		}
		else
		{
			*out = (*out)->as.expressionPrimary.expression;
		}

		return false;
	}

	return true;
}


static bool ast_func_def_internal(
	parser_t* parser,
	ast_node_t** out,
	const uint32_t line,
	const uint32_t column,
	const bool global
)
{
	/* Init the AST */
	*out = ast_node_new(AST_FUNC_DEF, line, column);
	(*out)->as.functionDef.isGlobal = global;


	/* Read identifier */
	if (!ast_identifier(parser, &(*out)->as.functionDef.identifier))
	{
		ast_node_destroy(*out);

		*out = parser_err_internal(
			parser,
			"function definition statement identifier parse failed"
		);

		return false;
	}


	/* Read the definition */
	if (
		!ast_func_def_value_internal(
			parser,
			&(*out)->as.functionDef.def,
			parser->current->line,
			parser->current->column
		)
	)
	{
		return !IS_AST_ERR((*out)->as.functionDef.def);
	}

	return true;
}


static bool ast_func_def_value_internal(
	parser_t* parser,
	ast_node_t** out,
	const uint32_t line,
	const uint32_t column
)
{
	/* Read ( */
	if (!parser_check_and_advance(parser, TOK_PAREN_LEFT))
	{
		*out = parser_err_internal(
			parser,
			"expected '(' while parsing function definition value statement"
		);

		return false;
	}


	/* Init AST */
	*out = ast_node_new(AST_FUNC_DEF_VAL, line, column);


	/* Read identifier list */
	arr_ast_node_init(&(*out)->as.functionDefValue.parameters);
	bool hadError = false;
	ast_node_t* parameter = NULL;

	if (!parser_check(parser, TOK_IDENT))
	{
		goto read_right_paren;
	}

read_parameter:
	if (!ast_identifier(parser, &parameter))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(parameter))
		{
			ast_node_destroy(parameter);

			parameter = parser_err_internal(
				parser,
				"function definition value statement parameter parse failed"
			);
		}

		hadError = true;
	}

	arr_ast_node_add(
		&(*out)->as.functionDefValue.parameters,
		parameter
	);

	if (parser_check_and_advance(parser, TOK_FIELD_SEPARATOR))
	{
		goto read_parameter;
	}


	/* Read ) */
read_right_paren:
	if (!parser_check_and_advance(parser, TOK_PAREN_RIGHT))
	{
		ast_node_destroy(*out);

		*out = parser_err_internal(
			parser,
			"expected ')' while parsing function definition value statement"
		);

		return false;
	}


	/* Read block */
	if (!ast_block(parser, &(*out)->as.functionDefValue.body))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.functionDefValue.body))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"function definition value statement body parse failed"
			);
		}
		else
		{
			*out = (*out)->as.functionDefValue.body;
		}

		return false;
	}

	return !hadError;
}


static bool ast_accessor_member(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;


	/* Read . */
	if (!parser_check_and_advance(parser, TOK_DOT))
	{
		*out =  parser_err_internal(
			parser,
			"expected '.' while parsing member accessor statement"
		);

		return false;
	}


	/* Init AST */
	*out = ast_node_new(AST_ACCESSOR_MEMBER, line, column);


	/* Read identifier */
	if (!ast_identifier(parser, &(*out)->as.accessorMember.identifier))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.accessorMember.identifier))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"member accessor statement identifier parse failed"
			);
		}
		else
		{
			*out = (*out)->as.accessorMember.identifier;
		}

		return false;
	}

	return true;
}


static bool ast_accessor_index(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;


	/* Read [ */
	if (!parser_check_and_advance(parser, TOK_BRACKET_LEFT))
	{
		*out =  parser_err_internal(
			parser,
			"expected '[' while parsing index accessor statement"
		);

		return false;
	}


	/* Init AST */
	*out = ast_node_new(AST_ACCESSOR_INDEX, line, column);


	/* Read expression */
	if (!ast_expr(parser, &(*out)->as.accessorIndex.expression))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.accessorIndex.expression))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"index accessor statement expression parse failed"
			);
		}
		else
		{
			*out = (*out)->as.accessorIndex.expression;
		}

		return false;
	}


	/* Read ] */
	if (!parser_check_and_advance(parser, TOK_BRACKET_RIGHT))
	{
		*out =  parser_err_internal(
			parser,
			"expected ']' while parsing index accessor statement"
		);

		return false;
	}

	return true;
}


static bool ast_accessor_call(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;


	/* Read ( */
	if (!parser_check_and_advance(parser, TOK_PAREN_LEFT))
	{
		*out =  parser_err_internal(
			parser,
			"expected '(' while parsing call accessor statement"
		);

		return false;
	}


	/* Init AST */
	*out = ast_node_new(AST_ACCESSOR_CALL, line, column);
	arr_ast_node_init(&(*out)->as.accessorCall.expressions);


	/*
	 * BUG: per EBNF, call_accessor = "(" [expression_list] ")" — the
	 * argument list is optional, but this always jumps into
	 * `read_expression` and unconditionally calls ast_expr() even when the
	 * very next token is ")" (a zero-arg call, e.g. `f()`). That attempt
	 * fails (there is no expression at ")"), and failure here currently
	 * crashes via the ast_expr_unary bug flagged above — there is no guard
	 * here analogous to the `TOK_IDENT` check in
	 * ast_func_def_value_internal's parameter-list parsing.
	 */
	/* Read the expression */
	bool hasError = false;
	ast_node_t* expression = NULL;

	if (parser_check(parser, TOK_PAREN_RIGHT))
	{
		goto read_right_paren;
	}

read_expression:
	if (!ast_expr(parser, &expression))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(expression))
		{
			ast_node_destroy(expression);

			expression = parser_err_internal(
				parser,
				"index accessor statement expression parse failed"
			);
		}

		hasError = true;

		arr_ast_node_add(&(*out)->as.accessorCall.expressions, expression);
	}

	if (parser_check_and_advance(parser, TOK_FIELD_SEPARATOR))
	{
		goto read_expression;
	}


read_right_paren:
	/* Read ) */
	if (!parser_check_and_advance(parser, TOK_PAREN_RIGHT))
	{
		*out =  parser_err_syntax(
			parser,
			"expected ')' while parsing call accessor statement"
		);

		return false;
	}

	return !hasError;
}


static bool ast_table_def(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;


	/* Read { */
	if (!parser_check_and_advance(parser, TOK_BRACE_LEFT))
	{
		*out = parser_err_internal(
			parser,
			"expected '{' while parsing table definition"
		);

		return false;
	}


	/* Init AST */
	*out = ast_node_new(AST_TABLE_DEF, line, column);
	arr_ast_node_init(&(*out)->as.tableDef.fields);


	/* An empty table has no fields to read */
	if (parser_check(parser, TOK_BRACE_RIGHT))
	{
		goto read_right_brace;
	}


	/* Read the fields */
	ast_node_t* field = NULL;

read_field:
	if (!ast_table_field(parser, &field))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(field))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"table definition field parse failed"
			);
		}
		else
		{
			ast_node_destroy(*out);

			*out = field;
		}

		return false;
	}

	arr_ast_node_add(&(*out)->as.tableDef.fields, field);


	/* A trailing separator before the closing '}' is allowed */
	if (parser_check_and_advance(parser, TOK_FIELD_SEPARATOR))
	{
		if (!parser_check(parser, TOK_BRACE_RIGHT))
		{
			goto read_field;
		}
	}


read_right_brace:
	/* Read } */
	if (!parser_check_and_advance(parser, TOK_BRACE_RIGHT))
	{
		ast_node_destroy(*out);

		*out = parser_err_syntax(
			parser,
			"expected '}' while parsing table definition"
		);

		return false;
	}

	return true;
}


static bool ast_table_field(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;


	/* Read [ */
	if (!parser_check_and_advance(parser, TOK_BRACKET_LEFT))
	{
		*out = parser_err_internal(
			parser,
			"expected '[' while parsing table field"
		);

		return false;
	}


	/* Init AST */
	*out = ast_node_new(AST_TABLE_FIELD, line, column);


	/* Read the key expression */
	if (!ast_expr(parser, &(*out)->as.tableField.key))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.tableField.key))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"table field key parse failed"
			);
		}
		else
		{
			*out = (*out)->as.tableField.key;
		}

		return false;
	}


	/* Read ] */
	if (!parser_check_and_advance(parser, TOK_BRACKET_RIGHT))
	{
		ast_node_destroy(*out);

		*out = parser_err_syntax(
			parser,
			"expected ']' while parsing table field"
		);

		return false;
	}


	/* Read = */
	if (!parser_check_and_advance(parser, TOK_EQUAL))
	{
		ast_node_destroy(*out);

		*out = parser_err_syntax(
			parser,
			"expected '=' while parsing table field"
		);

		return false;
	}


	/* Read the value expression */
	if (!ast_expr(parser, &(*out)->as.tableField.value))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR((*out)->as.tableField.value))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"table field value parse failed"
			);
		}
		else
		{
			*out = (*out)->as.tableField.value;
		}

		return false;
	}

	return true;
}


static bool ast_array_def(parser_t* parser, ast_node_t** out)
{
	const uint32_t line = parser->current->line;
	const uint32_t column = parser->current->column;


	/* Read [ */
	if (!parser_check_and_advance(parser, TOK_BRACKET_LEFT))
	{
		*out = parser_err_syntax(
			parser,
			"expected '[' while parsing array definition"
		);

		return false;
	}


	/* Init AST */
	*out = ast_node_new(AST_ARRAY_DEF, line, column);
	arr_ast_node_init(&(*out)->as.arrayDef.elements);


	/* An empty array has no elements to read */
	if (parser_check(parser, TOK_BRACKET_RIGHT))
	{
		goto read_right_bracket;
	}


	/* Read the elements */
	ast_node_t* element = NULL;

read_element:
	if (!ast_expr(parser, &element))
	{
		/*
		 * If the parsed ast is not an error but failed, this ast
		 * becomes an error
		 */
		if (!IS_AST_ERR(element))
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"array definition element parse failed"
			);
		}
		else
		{
			ast_node_destroy(*out);

			*out = element;
		}

		return false;
	}

	arr_ast_node_add(&(*out)->as.arrayDef.elements, element);


	/* A trailing separator before the closing ']' is allowed */
	if (parser_check_and_advance(parser, TOK_FIELD_SEPARATOR))
	{
		if (!parser_check(parser, TOK_BRACKET_RIGHT))
		{
			goto read_element;
		}
	}


read_right_bracket:
	/* Read ] */
	if (!parser_check_and_advance(parser, TOK_BRACKET_RIGHT))
	{
		ast_node_destroy(*out);

		*out = parser_err_syntax(
			parser,
			"expected ']' while parsing array definition"
		);

		return false;
	}

	return true;
}


static bool ast_literal(parser_t* parser, ast_node_t** out)
{
	*out = ast_node_new(
		AST_LITERAL,
		parser->current->line,
		parser->current->column
	);


	/* Handle true */
	if (parser_check_and_advance(parser, TOK_TRUE))
	{
		(*out)->as.literal.type = TOK_TRUE;

		return true;
	}


	/* Handle false */
	if (parser_check_and_advance(parser, TOK_FALSE))
	{
		(*out)->as.literal.type = TOK_FALSE;

		return true;
	}


	/* Handle character */
	if (parser_check(parser, TOK_CHAR))
	{
		(*out)->as.literal.type = TOK_CHAR;
		(*out)->as.literal.value.t_char = parser->current->content[0];

		parser_advance(parser);

		return true;
	}


	/* Handle string */
	if (parser_check(parser, TOK_STRING))
	{
		(*out)->as.literal.type = TOK_STRING;

		const size_t nameLength = parser->current->contentLength + 1;
		(*out)->as.literal.value.t_string = malloc(sizeof(char) * nameLength);
		if (NULL == (*out)->as.literal.value.t_string)
		{
			tula_exit_err_no_mem();
			UNREACHABLE_RETURN(false);
		}

		if (
			0 == str_copy_safe(
				(*out)->as.literal.value.t_string,
				parser->current->content,
				nameLength
			)
		)
		{
			ast_node_destroy(*out);

			*out = parser_err_internal(
				parser,
				"failed to copy string literal"
			);

			return false;
		}


		/* consume the token */
		parser_advance(parser);

		return true;
	}


#define HANDLE_INTEGER_LITERAL( 												\
	token, 																		\
	conv_func, 																	\
	val_field, 																	\
	name, 																		\
	literal_name, 																\
	min, 																		\
	max 																		\
)																				\
	do {																		\
		(*out)->as.literal.type = token;										\
																				\
		switch (																\
			conv_func(															\
				parser->current->content,										\
				&(*out)->as.literal.value.val_field								\
			)																	\
		)																		\
		{																		\
			case NUM_CONV_OK:													\
			{																	\
				parser_advance(parser);											\
				return true;													\
			}																	\
																				\
			case NUM_CONV_INVALID:												\
			{																	\
				ast_node_destroy(*out);											\
																				\
				*out = parser_err_syntax(										\
					parser,														\
					"expected " name											\
						" integer while parsing " literal_name					\
						" literal."												\
				);																\
																				\
				parser_advance(parser);											\
				return false;													\
			}																	\
																				\
			case NUM_CONV_EXCEEDS_RANGE:										\
			{																	\
				ast_node_destroy(*out);											\
																				\
				*out = parser_err_numeric_range(								\
					parser,														\
					"value exceeds " name " integer range."						\
				);																\
																				\
				parser_advance(parser);											\
				return false;													\
			}																	\
																				\
			case NUM_CONV_EXCEEDS_MIN:											\
			{																	\
				ast_node_destroy(*out);											\
																				\
				*out = parser_err_numeric_range(								\
					parser,														\
					"value exceeds " name " integer minimum "					\
						"(" TO_STRING(min) ")."									\
				);																\
																				\
				parser_advance(parser);											\
				return false;													\
			}																	\
																				\
			case NUM_CONV_EXCEEDS_MAX:											\
			{																	\
				ast_node_destroy(*out);											\
																				\
				*out = parser_err_numeric_range(								\
					parser,														\
					"value exceeds " name " integer maximum "					\
						"(" TO_STRING(max) ")."									\
				);																\
																				\
				parser_advance(parser);											\
				return false;													\
			}																	\
																				\
			UNREACHABLE_DEFAULT(break);											\
		}																		\
																				\
		UNREACHABLE_RETURN(false);												\
	} while(0);
/* Macro End */


#define HANDLE_FLOATING_LITERAL(												\
	token, 																		\
	conv_func, 																	\
	val_field, 																	\
	literal_name 																\
)																				\
	do {																		\
		(*out)->as.literal.type = token;										\
																				\
		switch (																\
			conv_func(															\
				parser->current->content,										\
				&(*out)->as.literal.value.val_field								\
			)																	\
		)																		\
		{																		\
			case NUM_CONV_OK:													\
			{																	\
				parser_advance(parser);											\
				return true;													\
			}																	\
																				\
			case NUM_CONV_INVALID:												\
			{																	\
				ast_node_destroy(*out);											\
																				\
				*out = parser_err_syntax(										\
					parser,														\
					"expected floating-point value while parsing "			\
						literal_name " literal."								\
				);																\
																				\
				parser_advance(parser);											\
				return false;													\
			}																	\
																				\
			case NUM_CONV_EXCEEDS_RANGE:										\
			{																	\
				ast_node_destroy(*out);											\
																				\
				*out = parser_err_numeric_range(								\
					parser,														\
					"value exceeds " literal_name " range."					\
				);																\
																				\
				parser_advance(parser);											\
				return false;													\
			}																	\
																				\
			case NUM_CONV_EXCEEDS_MIN:											\
			case NUM_CONV_EXCEEDS_MAX:											\
			UNREACHABLE_DEFAULT(break);											\
		}																		\
																				\
		UNREACHABLE_RETURN(false);												\
	} while(0);
/* Macro End */

	/* Handle int8 */
	if (parser_check(parser, TOK_INT8))
	{
		HANDLE_INTEGER_LITERAL(
			TOK_INT8,
			str_to_int8,
			t_int8,
			"signed 8-bit",
			"int8",
			INT8_MIN,
			INT8_MAX
		)
	}

	/* Handle uint8 */
	if (parser_check(parser, TOK_UINT8))
	{
		HANDLE_INTEGER_LITERAL(
			TOK_UINT8,
			str_to_uint8,
			t_uint8,
			"unsigned 8-bit",
			"uint8",
			0,
			UINT8_MAX
		)
	}

	/* Handle int16 */
	if (parser_check(parser, TOK_INT16))
	{
		HANDLE_INTEGER_LITERAL(
			TOK_INT16,
			str_to_int16,
			t_int16,
			"signed 16-bit",
			"int16",
			INT16_MIN,
			INT16_MAX
		)
	}

	/* Handle uint16 */
	if (parser_check(parser, TOK_UINT16))
	{
		HANDLE_INTEGER_LITERAL(
			TOK_UINT16,
			str_to_uint16,
			t_uint16,
			"unsigned 16-bit",
			"uint16",
			0,
			UINT16_MAX
		)
	}

	/* Handle int32 */
	if (parser_check(parser, TOK_INT32))
	{
		HANDLE_INTEGER_LITERAL(
			TOK_INT32,
			str_to_int32,
			t_int32,
			"signed 32-bit",
			"int32",
			INT32_MIN,
			INT32_MAX
		)
	}

	/* Handle uint32 */
	if (parser_check(parser, TOK_UINT32))
	{
		HANDLE_INTEGER_LITERAL(
			TOK_UINT32,
			str_to_uint32,
			t_uint32,
			"unsigned 32-bit",
			"uint32",
			0,
			UINT32_MAX
		)
	}

	/* Handle int64 */
	if (parser_check(parser, TOK_INT64))
	{
		HANDLE_INTEGER_LITERAL(
			TOK_INT64,
			str_to_int64,
			t_int64,
			"signed 64-bit",
			"int64",
			INT64_MIN,
			INT64_MAX
		)
	}

	/* Handle uint64 */
	if (parser_check(parser, TOK_UINT64))
	{
		HANDLE_INTEGER_LITERAL(
			TOK_UINT64,
			str_to_uint64,
			t_uint64,
			"unsigned 64-bit",
			"uint64",
			0,
			UINT64_MAX
		)
	}

	/* Handle float */
	if (parser_check(parser, TOK_FLOAT))
	{
		HANDLE_FLOATING_LITERAL(
			TOK_FLOAT,
			str_to_float,
			t_float,
			"float"
		)
	}

	/* Handle double */
	if (parser_check(parser, TOK_DOUBLE))
	{
		HANDLE_FLOATING_LITERAL(
			TOK_DOUBLE,
			str_to_double,
			t_double,
			"double"
		)
	}

	return false;
}


static bool ast_identifier(parser_t* parser, ast_node_t** out)
{
	/* check for identifier token */
	if (!parser_check(parser, TOK_IDENT))
	{
		*out = parser_err_syntax(
			parser,
			"expected identifier while parsing identifier"
		);

		return false;
	}


	*out = ast_node_new(
		AST_IDENTIFIER,
		parser->current->line,
		parser->current->column
	);


	const size_t nameLength = parser->current->contentLength + 1;
	(*out)->as.identifier.name = malloc(sizeof(char) * nameLength);
	if (NULL == (*out)->as.identifier.name)
	{
		tula_exit_err_no_mem();
		UNREACHABLE_RETURN(false);
	}


	if (
		0 == str_copy_safe(
			(*out)->as.identifier.name,
			parser->current->content,
			nameLength
		)
	)
	{
		ast_node_destroy(*out);

		*out = parser_err_internal(
			parser,
			"failed to copy identifier name string"
		);

		return false;
	}


	/* consume the identifier */
	parser_advance(parser);

	return true;
}


parser_t* parser_new(scanner_t* scanner)
{
	if (NULL == scanner)
	{
		return NULL;
	}

	parser_t* parser = malloc(sizeof(parser_t));
	if (NULL == parser)
	{
		tula_exit_err_no_mem();
		UNREACHABLE_RETURN(NULL);
	}

	parser->scanner = scanner;
	parser->ast = NULL;
	parser->current = NULL;
	parser->hadError = false;

	/* Prime the cursor with the first token */
	parser_advance(parser);

	return parser;
}


void parser_destroy(parser_t* parser)
{
	if (NULL == parser)
	{
		return;
	}

	/* Per the engine's ownership model the parser owns its scanner. */
	if (NULL != parser->scanner)
	{
		scanner_destroy(parser->scanner);
		parser->scanner = NULL;
	}

	if (NULL != parser->ast)
	{
		ast_node_destroy(parser->ast);
		parser->ast = NULL;
	}

	free(parser);
}


ast_node_t* parser_parse(parser_t* parser)
{
	if (NULL == parser)
	{
		return NULL;
	}

	if (NULL == parser->ast)
	{
		if (!ast_program(parser, &parser->ast))
		{
			err_print_f("parser failure!");
		}
	}

	return parser->ast;
}
