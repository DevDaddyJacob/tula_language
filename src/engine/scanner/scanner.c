#include "scanner.h"

#include <string.h>

#include "common/exit.h"
#include "common/numeric.h"
#include "common/strings.h"

/*
 * ==================================================
 * Macros
 * ==================================================
*/

/* Longest literal values: "-128b" and "255ub" */
#define SCANNER_INT_8_MAX_CHARS 5

/* Longest literal values: "-32768s" and "65535us" */
#define SCANNER_INT_16_MAX_CHARS 7

/* Longest literal values: "-2147483648" and "4294967295u" */
#define SCANNER_INT_32_MAX_CHARS 11

/* Longest literal values: "-9223372036854775808ul" and "18446744073709551615ul" */
#define SCANNER_INT_64_MAX_CHARS 22

/* Covers literals up to "-0." + 149 frac digits (2^-149) */
#define SCANNER_FLOAT_MAX_CHARS 152

/* Covers literals up to "-0." + 1074 frac digits + "d" */
#define SCANNER_DOUBLE_MAX_CHARS 1078

#define UNEXPECTED_CHARACTER_MSG(varMsg, varChar)		\
	char varMsg[27] = "Unexpected character: '"; 	\
	switch (varChar) 								\
	{ 												\
		case '\t': 									\
		{ 											\
			varMsg[23] = '\\'; 						\
			varMsg[24] = 't'; 						\
			varMsg[25] = '\''; 						\
			break; 									\
		} 											\
		case '\r': 									\
		{ 											\
			varMsg[23] = '\\'; 						\
			varMsg[24] = 'r'; 						\
			varMsg[25] = '\''; 						\
			break; 									\
		} 											\
		case '\n': 									\
		{ 											\
			varMsg[23] = '\\'; 						\
			varMsg[24] = 'n'; 						\
			varMsg[25] = '\''; 						\
			break; 									\
		} 											\
		case '\0': 									\
		{ 											\
			varMsg[23] = '\\'; 						\
			varMsg[24] = '0'; 						\
			varMsg[25] = '\''; 						\
			break; 									\
		} 											\
		default: 									\
		{ 											\
			varMsg[23] = (char) varChar; 			\
			varMsg[24] = '\''; 						\
			varMsg[25] = '\0'; 						\
			break; 									\
		} 											\
	}												\
	varMsg[26] = '\0';


/*
 * ==================================================
 * Typedefs & Prototypes
 * ==================================================
 */

static token_type_t try_infer_identifier_type(
	const char* content,
	size_t contentLength,
	int32_t offset,
	token_type_t type,
	bool useAltValue
);


static token_type_t get_identifier_type(
	const char* content,
	size_t contentLength
);


static void scanner_skip_whitespace(const scanner_t* scanner);


static token_t* scanner_consume_operator(
	const scanner_t* scanner,
	token_type_t type,
	size_t size
);


static token_t* scanner_consume_identifier(const scanner_t* scanner);


static token_t* scanner_consume_number(const scanner_t* scanner);


static token_t* scanner_consume_string(const scanner_t* scanner);


static token_t* scanner_consume_char(const scanner_t* scanner);

/*
 * ==================================================
 * Module Level Variables & Constants
 * ==================================================
 */

/* int magicNumber = 420; */


/*
 * ==================================================
 * Function Definitions
 * ==================================================
 */

static token_type_t try_infer_identifier_type(
	const char* content,
	const size_t contentLength,
	const int32_t offset,
	const token_type_t type,
	const bool useAltValue
)
{
	if (!TOKENS_IS_KEYWORD[type] && !TOKENS_IS_OPERATOR[type])
	{
		return TOK_IDENT;
	}

	const char* typeValue;
	if (useAltValue)
	{
		typeValue = TOKENS_VALUE_ALT[type];
	}
	else
	{
		typeValue = TOKENS_VALUE[type];
	}

	if (NULL == typeValue)
	{
		return TOK_IDENT;
	}

	/*
	 * The identifier must match the keyword exactly, not merely start with it.
	 * An identifier that is longer than the keyword (e.g. "format" vs "for",
	 * "vargs" vs "var") shares a prefix but is a plain identifier, so require
	 * equal lengths before comparing the remaining characters.
	 */
	if (contentLength != strlen(typeValue))
	{
		return TOK_IDENT;
	}

	for (size_t i = (size_t) offset; i < contentLength; i++)
	{
		if (typeValue[i] != content[i])
		{
			return TOK_IDENT;
		}
	}

	return type;
}


static token_type_t get_identifier_type(
	const char* content,
	const size_t contentLength
)
{
	if (1 == contentLength)
	{
		goto end_with_default;
	}

	switch (content[0])
	{
		case 'a':
		{
			/* keyword "and" */
			return try_infer_identifier_type(
				content, contentLength,
				1,
				TOK_AND,
				false
			);
		}

		case 'b':
		{
			/* keyword "break" */
			return try_infer_identifier_type(
				content, contentLength,
				1,
				TOK_BREAK,
				false
			);
		}

		case 'c':
		{
			goto handle_c;
		}

		case 'd':
		{
			goto handle_d;
		}

		case 'e':
		{
			goto handle_e;
		}

		case 'f':
		{
			goto handle_f;
		}

		case 'g':
		{
			/* keyword "global" */
			return try_infer_identifier_type(
				content, contentLength,
				1,
				TOK_GLOBAL,
				false
			);
		}

		case 'i':
		{
			goto handle_i;
		}

		case 'n':
		{
			/* keyword "not" */
			return try_infer_identifier_type(
				content, contentLength,
				1,
				TOK_NOT,
				false
			);
		}

		case 'o':
		{
			/* keyword "or" */
			return try_infer_identifier_type(
				content, contentLength,
				1,
				TOK_OR,
				false
			);
		}

		case 'r':
		{
			/* keyword "return" */
			return try_infer_identifier_type(
				content, contentLength,
				1,
				TOK_RETURN,
				false
			);
		}

		case 's':
		{
			/* keyword "set" */
			return try_infer_identifier_type(
				content, contentLength,
				1,
				TOK_SET,
				false
			);
		}

		case 't':
		{
			/* keyword "true" */
			return try_infer_identifier_type(
				content, contentLength,
				1,
				TOK_TRUE,
				false
			);
		}

		case 'u':
		{
			/* keyword "unset" */
			return try_infer_identifier_type(
				content, contentLength,
				1,
				TOK_UNSET,
				false
			);
		}

		case 'v':
		{
			/* keyword "variable" */
			const token_type_t inferred = try_infer_identifier_type(
				content, contentLength,
				1,
				TOK_VARIABLE,
				false
			);

			if (TOK_VARIABLE != inferred)
			{
				/* keyword "var" */
				return try_infer_identifier_type(
					content, contentLength,
					1,
					TOK_VARIABLE,
					true
				);
			}

			return inferred;
		}

		case 'w':
		{
			/* keyword "while" */
			return try_infer_identifier_type(
				content, contentLength,
				1,
				TOK_WHILE,
				false
			);
		}

		DEFAULT_BREAK
	}


end_with_default:
	return TOK_IDENT;


handle_c:
	if (2 > contentLength)
	{
		goto end_with_default;
	}

	switch (content[1])
	{
		case 'o':
		{
			goto handle_co;
		}

		DEFAULT_BREAK
	}

	goto end_with_default;


handle_co:
	if (3 > contentLength)
	{
		goto end_with_default;
	}

	switch (content[2])
	{
		case 'n':
		{
			goto handle_con;
		}

		DEFAULT_BREAK
	}

	goto end_with_default;


handle_con:
	if (4 > contentLength)
	{
		goto end_with_default;
	}

	switch (content[3])
	{
		case 's':
		{
			goto handle_cons;
		}

		case 't':
		{
			/* keyword "continue" */
			return try_infer_identifier_type(
				content, contentLength,
				4,
				TOK_CONTINUE,
				false
			);
		}

		DEFAULT_BREAK
	}

	goto end_with_default;


handle_cons:
	if (5 > contentLength)
	{
		goto end_with_default;
	}

	switch (content[4])
	{
		case 't':
		{
			if (6 > contentLength)
			{
				/* keyword "const" */
				return TOK_CONSTANT;
			}

			switch (content[4])
			{
				case ' ':
				case '\t':
				case '\r':
				case '\n':
				{
					/* keyword "const" */
					return TOK_CONSTANT;
				}

				default:
				{
					/* keyword "constant" */
					return try_infer_identifier_type(
						content, contentLength,
						5,
						TOK_CONSTANT,
						false
					);
				}
			}
		}

		DEFAULT_BREAK
	}

	goto end_with_default;


handle_d:
	if (2 > contentLength)
	{
		goto end_with_default;
	}

	switch (content[1])
	{
		case 'e':
		{
			goto handle_de;
		}

		case 'o':
		{
			/* keyword "do" */
			return TOK_DO;
		}

		DEFAULT_BREAK
	}

	goto end_with_default;


handle_de:
	if (3 > contentLength)
	{
		goto end_with_default;
	}

	switch (content[2])
	{
		case 'f':
		{
			if (4 > contentLength)
			{
				/* keyword "def" */
				return TOK_DEFINE;
			}

			switch (content[3])
			{
				case ' ':
				case '\t':
				case '\r':
				case '\n':
				{
					/* keyword "def" */
					return TOK_DEFINE;
				}

				default:
				{
					/* keyword "define" */
					return try_infer_identifier_type(
						content, contentLength,
						4,
						TOK_DEFINE,
						false
					);
				}
			}

			break;
		}

		DEFAULT_BREAK
	}

	goto end_with_default;


handle_e:
	if (2 > contentLength)
	{
		goto end_with_default;
	}

	switch (content[1])
	{
		case 'l':
		{
			/* keyword "else" */
			return try_infer_identifier_type(
				content, contentLength,
				2,
				TOK_ELSE,
				false
			);
		}

/*		case 'm':*/
/*		{*/
			/* keyword "emit" */
/*			return try_infer_identifier_type(*/
/*				content, contentLength,*/
/*				2,*/
/*				TOK_EMIT,*/
/*				false*/
/*			);*/
/*		}*/

		DEFAULT_BREAK
	}

	goto end_with_default;


handle_f:
	if (2 > contentLength)
	{
		goto end_with_default;
	}

	switch (content[1])
	{
		case 'a':
		{
			/* keyword "false" */
			return try_infer_identifier_type(
				content, contentLength,
				2,
				TOK_FALSE,
				false
			);
		}

		case 'o':
		{
			/* keyword "for" */
			return try_infer_identifier_type(
				content, contentLength,
				2,
				TOK_FOR,
				false
			);
		}

		case 'u':
		{
			/* keyword "function" */
			const token_type_t inferred = try_infer_identifier_type(
				content, contentLength,
				2,
				TOK_FUNC,
				false
			);

			if (TOK_FUNC != inferred)
			{
				/* keyword "func" */
				return try_infer_identifier_type(
					content, contentLength,
					2,
					TOK_FUNC,
					true
				);
			}

			return inferred;
		}

		DEFAULT_BREAK
	}

	goto end_with_default;


handle_i:
	if (2 > contentLength)
	{
		goto end_with_default;
	}

	switch (content[1])
	{
		case 'f':
		{
			/* keyword "if" */
			return TOK_IF;
		}

		case 's':
		{
			/* keyword "isSet" */
			return try_infer_identifier_type(
				content, contentLength,
				2,
				TOK_IS_SET,
				false
			);
		}

		DEFAULT_BREAK
	}

	goto end_with_default;
}


static void scanner_skip_whitespace(const scanner_t* scanner)
{
	while (buf_reader_has_next(scanner->reader))
	{
		switch (buf_reader_peek(scanner->reader))
		{
			/* handle standard whitespace characters */
			case ' ':
			case '\r':
			case '\t':
			case '\n':
			{
				buf_reader_consume(scanner->reader);
				break;
			}

			/* handle comments which are essentially honorary whitespace */
			case '/':
			{
				const int32_t nextChar = buf_reader_peek_n(scanner->reader, 1);

				if ('/' == nextChar)
				{
					while (
						buf_reader_has_next(scanner->reader)
						&& '\n' != buf_reader_peek(scanner->reader)
					)
					{
						buf_reader_consume(scanner->reader);
					}

					continue;
				}

				if ('*' == nextChar)
				{
					/* eat the '/' and the '*' to prime the while loop */
					buf_reader_consume(scanner->reader);
					buf_reader_consume(scanner->reader);

					while (
						buf_reader_has_next(scanner->reader)
						&& '*' != buf_reader_peek(scanner->reader)
						&& '/' != buf_reader_peek_n(scanner->reader, 1)
					)
					{
						buf_reader_consume(scanner->reader);
					}

					/* consume the trailing end comment chars */
					buf_reader_consume(scanner->reader);
					buf_reader_consume(scanner->reader);

					continue;
				}
			}

			default:
			{
				return;
			}
		}
	}
}


static token_t* scanner_consume_operator(
	const scanner_t* scanner,
	const token_type_t type,
	const size_t size
)
{
	const uint32_t startLine = scanner->reader->lineNumber;
	const uint32_t startCol = scanner->reader->columnNumber;

	for (size_t i = 0; i < size; i++)
	{
		buf_reader_consume(scanner->reader);
	}

	return token_new(
		type,
		startLine,
		startCol,
		TOKENS_VALUE[type],
		size
	);
}


static token_t* scanner_consume_identifier(const scanner_t* scanner)
{
	const uint32_t startLine = scanner->reader->lineNumber;
	const uint32_t startCol = scanner->reader->columnNumber;

	uint32_t i = 0;
	char buffer[TOKEN_MAX_LENGTH] = { 0 };

	/*
	 * First char cannot be numeric
	 * At this point we assume the next char is not a number, otherwise
	 * we would have expected a call to consume_number instead.
	 */
	buffer[i++] = (char) buf_reader_read(scanner->reader);

	int32_t nextChar = buf_reader_peek(scanner->reader);
	while (
		buf_reader_has_next(scanner->reader)
		&& ('_' == nextChar
			|| char_is_alpha(nextChar)
			|| char_is_digit(nextChar))
		&& TOKEN_MAX_LENGTH > i
	)
	{
		buffer[i++] = (char) buf_reader_read(scanner->reader);
		nextChar = buf_reader_peek(scanner->reader);
	}

	if (TOKEN_MAX_LENGTH <= i)
	{
		return token_new_error(
			scanner->reader->lineNumber,
			scanner->reader->columnNumber,
			"Identifier too long! Identifiers cannot exceed " \
				TO_STRING(TOKEN_MAX_LENGTH) " characters."
		);
	}

	return token_new(
		get_identifier_type(buffer, i),
		startLine,
		startCol,
		buffer,
		i
	);
}


static token_t* scanner_consume_number(const scanner_t* scanner)
{
	const uint32_t startLine = scanner->reader->lineNumber;
	const uint32_t startCol = scanner->reader->columnNumber;


	/* Do a first pass to determine the numeric type */
	token_type_t type = TOTAL_TOKENS;

	bool isNegative = false;
	bool isFloatingPoint = false;
	uint32_t charsSeeked = 0;
	int32_t nextChar;
	while (
		TOTAL_TOKENS == type
		&& (nextChar = buf_reader_peek_n(scanner->reader, charsSeeked++)) != -1
	)
	{
		if (1 == charsSeeked && '-' == nextChar)
		{
			isNegative = true;
			continue;
		}

		if ('.' == nextChar)
		{
			isFloatingPoint = true;
			continue;
		}

		if (char_is_digit(nextChar))
		{
			continue;
		}

		switch (nextChar)
		{
			case ' ':
			case '\t':
			case '\r':
			case '\n':
			case '\0':
			{
				charsSeeked--;

				if (isFloatingPoint)
				{
					type = TOK_FLOAT;
				}
				else
				{
					type = TOK_INT32;
				}

				break;
			}

			case 'u':
			{
				if (isFloatingPoint)
				{
					return token_new_error(
						startLine,
						startCol + charsSeeked,
						"Unexpected character 'u' in numeric literal!"
					);
				}

				if (isNegative)
				{
					return token_new_error(
						startLine,
						startCol,
						"Unsigned numeric literals cannot be negative!"
					);
				}

				const int32_t nextNextChar
					= buf_reader_peek_n(scanner->reader, charsSeeked++);

				switch (nextNextChar)
				{
					case ' ':
					case '\t':
					case '\r':
					case '\n':
					case '\0':
					{
						charsSeeked--;
						type = TOK_UINT32;
						break;
					}

					case 'b':
					{
						type = TOK_UINT8;
						break;
					}

					case 's':
					{
						type = TOK_UINT16;
						break;
					}

					case 'l':
					{
						type = TOK_UINT64;
						break;
					}

					default:
					{
						UNEXPECTED_CHARACTER_MSG(msg, nextNextChar)
						return token_new_error(
							startLine,
							startCol + charsSeeked,
							msg
						);
					}
				}

				break;
			}

			case 'b':
			{
				if (isFloatingPoint)
				{
					return token_new_error(
						startLine,
						startCol + charsSeeked,
						"Unexpected character 'b' in numeric literal!"
					);
				}

				type = TOK_INT8;
				break;
			}

			case 's':
			{
				if (isFloatingPoint)
				{
					return token_new_error(
						startLine,
						startCol + charsSeeked,
						"Unexpected character 's' in numeric literal!"
					);
				}

				type = TOK_INT16;
				break;
			}

			case 'l':
			{
				if (isFloatingPoint)
				{
					return token_new_error(
						startLine,
						startCol + charsSeeked,
						"Unexpected character 'l' in numeric literal!"
					);
				}

				type = TOK_INT64;
				break;
			}

			case 'd':
			{
				if (!isFloatingPoint)
				{
					return token_new_error(
						startLine,
						startCol + charsSeeked,
						"Unexpected character 'd' in numeric literal!"
					);
				}

				type = TOK_DOUBLE;
				break;
			}

			/*
			 * BUG: this default treats any character that isn't a digit or
			 * one of the recognized suffix starts (u/b/s/l/d) as "end of
			 * number" rather than an error, so e.g. "2.5i8" silently ends
			 * the number at "2.5" and leaves "i8" to be scanned afterward as
			 * a separate, unrelated identifier token instead of producing a
			 * syntax error for the bogus 'i' suffix.
			 */
			default:
			{
				charsSeeked--;

				if (isFloatingPoint)
				{
					type = TOK_FLOAT;
				}
				else
				{
					type = TOK_INT32;
				}
				break;
			}
		}
	}


	/*
	 * There is an edge case where if a number is the last thing in the file
	 * the above loop may never enter the path to choose the type, if this
	 * happens, assume it's a default / plain number and assume TOK_INT32
	 */
	if (-1 == nextChar && TOTAL_TOKENS == type)
	{
		type = isFloatingPoint ? TOK_FLOAT : TOK_INT32;
	}


	uint32_t bufferSize;
	switch (type)
	{
		case TOK_INT8:
		case TOK_UINT8:
		{
			bufferSize = SCANNER_INT_8_MAX_CHARS + 1;
			break;
		}

		case TOK_INT16:
		case TOK_UINT16:
		{
			bufferSize = SCANNER_INT_16_MAX_CHARS + 1;
			break;
		}

		case TOK_INT32:
		case TOK_UINT32:
		{
			bufferSize = SCANNER_INT_32_MAX_CHARS + 1;
			break;
		}

		case TOK_INT64:
		case TOK_UINT64:
		{
			bufferSize = SCANNER_INT_64_MAX_CHARS + 1;
			break;
		}

		case TOK_FLOAT:
		{
			bufferSize = SCANNER_FLOAT_MAX_CHARS + 1;
			break;
		}

		case TOK_DOUBLE:
		{
			bufferSize = SCANNER_DOUBLE_MAX_CHARS + 1;
			break;
		}

		default:
		{
			err_print_f("Scanner Failure: failed to determine number type");
			err_print_f("\t startLine\t\t: %u", startLine);
			err_print_f("\t startCol\t\t: %u", startCol);
			err_print_f("\t type\t\t\t: %d", type);
			err_print_f("\t isNegative\t\t: %d", isNegative);
			err_print_f("\t isFloatingPoint\t: %d", isFloatingPoint);
			err_print_f("\t charsSeeked\t\t: %u", charsSeeked);
			for (uint32_t i = 0; i < charsSeeked; i++)
			{
				const int32_t c = buf_reader_peek_n(scanner->reader, i);

				switch (c)
				{
					case '\t':
					{
						err_print_f("\t\t [%u]\t: '\\t'\t(%u)", i, c);
						break;
					}

					case '\n':
					{
						err_print_f("\t\t [%u]\t: '\\n'\t(%u)", i, c);
						break;
					}

					case '\0':
					{
						err_print_f("\t\t [%u]\t: '\\0'\t(%u)", i, c);
						break;
					}

					default:
					{
						err_print_f("\t\t [%u]\t: '%c'\t(%u)", i, c, c);
						break;
					}
				}
			}
			err_print_f("\n");

			tula_exit_err_internal(
				"Entered illegal state while scanning numeric"
			);

			UNREACHABLE_RETURN(NULL);
		}
	}

	char* buffer = malloc(sizeof(char) * bufferSize);
	if (NULL == buffer)
	{
		tula_exit_err_no_mem();
		UNREACHABLE_RETURN(NULL);
	}

	memset(buffer, 0, bufferSize);


	uint32_t i = 0;
	nextChar = -1;
	while (
		i < charsSeeked
		&& buf_reader_has_next(scanner->reader)
		&& (nextChar = buf_reader_read(scanner->reader)) != -1
	)
	{
		buffer[i++] = (char) nextChar;
	}

	if (
		i == bufferSize - 1
		&& buf_reader_has_next(scanner->reader)
		&& char_is_digit(buf_reader_peek(scanner->reader))
	)
	{
		free(buffer);
		return token_new_error(
			startLine,
			startCol + i + 1,
			"Numeric literal exceeds maximum characters for data type!"
		);
	}


	token_t* token = token_new(
		type,
		startLine,
		startCol,
		buffer,
		i
	);

	free(buffer);

	return token;
}


static token_t* scanner_consume_string(const scanner_t* scanner)
{
	const uint32_t startLine = scanner->reader->lineNumber;
	const uint32_t startCol = scanner->reader->columnNumber;

	uint32_t i = 0;
	char buffer[TOKEN_STRING_MAX_LENGTH] = { 0 };

	/* Don't include the first character (") in the string */
	buf_reader_consume(scanner->reader);

	int32_t nextChar = buf_reader_peek(scanner->reader);
	bool inEscapeSequence = false;
	while (
		buf_reader_has_next(scanner->reader)
		&& (inEscapeSequence || '"' != nextChar)
		&& TOKEN_STRING_MAX_LENGTH > i
	)
	{
		if (!inEscapeSequence && '\\' == nextChar)
		{
			buf_reader_consume(scanner->reader);
			inEscapeSequence = true;
		}
		else
		{
			inEscapeSequence = false;
			buffer[i++] = (char) buf_reader_read(scanner->reader);
		}

		nextChar = buf_reader_peek(scanner->reader);
	}


	if (!buf_reader_has_next(scanner->reader))
	{
		return token_new_error(
			scanner->reader->lineNumber,
			scanner->reader->columnNumber,
			"Unterminated string literal! Expected closing '\"'."
		);
	}


	/* Consume the trialing '"' */
	buf_reader_consume(scanner->reader);


	if (TOKEN_STRING_MAX_LENGTH <= i)
	{
		return token_new_error(
			scanner->reader->lineNumber,
			scanner->reader->columnNumber,
			"String too long! Strings cannot exceed " \
				TO_STRING(TOKEN_STRING_MAX_LENGTH) " characters."
		);
	}

	return token_new(
		TOK_STRING,
		startLine,
		startCol,
		buffer,
		i
	);
}


static token_t* scanner_consume_char(const scanner_t* scanner)
{
	const uint32_t startLine = scanner->reader->lineNumber;
	const uint32_t startCol = scanner->reader->columnNumber;

	/* Don't include the first character (') in the string */
	buf_reader_consume(scanner->reader);

	uint8_t buffer[1] = { 0 };
	buffer[0] = (uint8_t)buf_reader_read(scanner->reader);


	/* Handle escape sequences */
	if ('\\' == buffer[0])
	{
		static const uint8_t escape_map[256] = {
			['0'] 	= '\0',		/* 0x00 - Null terminator */
			['a'] 	= '\a',		/* 0x07 - Alert / bell */
			['b'] 	= '\b',		/* 0x08 - Backspace */
			['n'] 	= '\n',		/* 0x09 - Horizontal tab */
			['t'] 	= '\t',		/* 0x0A - Newline (LF) */
			['v'] 	= '\v',		/* 0x0B - Vertical tab */
			['f'] 	= '\f',		/* 0x0C - Form feed */
			['r'] 	= '\r',		/* 0x0D - Carriage return */
			['"'] 	= '"',		/* 0x22 - Double quote */
			['\''] 	= '\'',		/* 0x27 - Single quote */
			['\\'] 	= '\\',		/* 0x5C - Backslash */
		};

		const uint8_t next = (uint8_t)buf_reader_peek(scanner->reader);
		if (0 == escape_map[next] && '0' != next && 'x' != next)
		{
			return token_new_error(
				scanner->reader->lineNumber,
				scanner->reader->columnNumber,
				"Invalid escape sequence!"
			);
		}

		// Handle the escape sequence being a hex byte
		if ('x' == next)
		{
			buf_reader_consume(scanner->reader);

			const int32_t hexHigh = (uint8_t)buf_reader_read(scanner->reader);
			if (!char_is_hex(hexHigh))
			{
				char errMsg[57] = "Invalid escape sequence! "
					  "Expected hex character, got ' '.";
				errMsg[54] = (char)hexHigh;

				return token_new_error(
					scanner->reader->lineNumber,
					scanner->reader->columnNumber,
					errMsg
				);
			}


			const uint8_t hexLow = (uint8_t)buf_reader_read(scanner->reader);
			if (!char_is_hex(hexLow))
			{
				char errMsg[57] = "Invalid escape sequence! "
					  "Expected hex character, got ' '.";
				errMsg[54] = (char)hexLow;

				return token_new_error(
					scanner->reader->lineNumber,
					scanner->reader->columnNumber,
					errMsg
				);
			}

			buffer[0] = (uint8_t)
				((hex_nibble(hexHigh) << 4) | hex_nibble(hexLow));
		}


		if (0 != escape_map[next] || '0' == next)
		{
			buffer[0] = escape_map[next];
			buf_reader_consume(scanner->reader);
		}
	}


	if ('\'' != buf_reader_peek(scanner->reader))
	{
		return token_new_error(
			scanner->reader->lineNumber,
			scanner->reader->columnNumber,
			"Unexpected character! Expected \"'\"."
		);
	}

	/* Consume the trialing ' */
	buf_reader_consume(scanner->reader);

	return token_new(
		TOK_CHAR,
		startLine,
		startCol,
		buffer,
		1
	);
}


scanner_t* scanner_new(buf_reader_t* reader)
{
	if (NULL == reader)
	{
		return NULL;
	}

	scanner_t* scanner = malloc(sizeof(scanner_t));
	if (NULL == scanner)
	{
		return NULL;
	}

	arr_token_t* tokens = malloc(sizeof(arr_token_t));
	if (NULL == tokens)
	{
		free(scanner);
		return NULL;
	}

	scanner->reader = reader;
	scanner->tokens = tokens;
	arr_token_init(scanner->tokens);

	return scanner;
}


void scanner_destroy(scanner_t* scanner)
{
	if (NULL == scanner)
	{
		return;
	}

	if (NULL != scanner->reader)
	{
		buf_reader_destroy(scanner->reader);
		scanner->reader = NULL;
	}

	if (NULL != scanner->tokens)
	{
		arr_token_destroy(scanner->tokens);
		scanner->tokens = NULL;
	}

	free(scanner);
}


const token_t* scanner_read_next(scanner_t* scanner)
{
#define CONSUME_TOKEN(consumer) \
	do { \
		const token_t* token = consumer; \
		if (NULL == token) \
		{ \
			tula_exit_err_no_mem(); \
			UNREACHABLE_RETURN(NULL); \
		} \
		arr_token_add(scanner->tokens, token); \
		return token; \
	} while (false)

	if (NULL == scanner)
	{
		return NULL;
	}


	const uint32_t preSkipLine = scanner->reader->lineNumber;
	const uint32_t preSkipColumn = scanner->reader->columnNumber;


	/* Consume any whitespace at the start */
	scanner_skip_whitespace(scanner);


	/* Make sure there is still content left */
	if (!buf_reader_has_next(scanner->reader))
	{
		CONSUME_TOKEN(token_new_eos(preSkipLine, preSkipColumn));
	}


	/* Determine how to consume the token based on the next character */
	const int32_t nextChar = buf_reader_peek(scanner->reader);

	if ('_' == nextChar || char_is_alpha(nextChar))
	{
		CONSUME_TOKEN(scanner_consume_identifier(scanner));
	}

	if (char_is_digit(nextChar))
	{
		CONSUME_TOKEN(scanner_consume_number(scanner));
	}

	if ('.' == nextChar && char_is_digit(buf_reader_peek_n(scanner->reader, 1)))
	{
		CONSUME_TOKEN(scanner_consume_number(scanner));
	}

	switch (nextChar)
	{
		case '\0':
		{
			CONSUME_TOKEN(token_new_eos(preSkipLine, preSkipColumn));
		}

		case '"':
		{
			CONSUME_TOKEN(scanner_consume_string(scanner));
		}

		case '\'':
		{
			CONSUME_TOKEN(scanner_consume_char(scanner));
		}

		case '(':
		{
			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_PAREN_LEFT, 1));
		}

		case ')':
		{
			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_PAREN_RIGHT, 1));
		}

		case '[':
		{
			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_BRACKET_LEFT, 1));
		}

		case ']':
		{
			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_BRACKET_RIGHT, 1));
		}

		case '{':
		{
			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_BRACE_LEFT, 1));
		}

		case '}':
		{
			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_BRACE_RIGHT, 1));
		}

		case '.':
		{
			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_DOT, 1));
		}

		case ',':
		{
			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_COMMA, 1));
		}

		case '=':
		{
			if ('=' == buf_reader_peek_n(scanner->reader, 1))
			{
				CONSUME_TOKEN(scanner_consume_operator(
					scanner,
					TOK_EQUAL_EQUAL,
					2
				));
			}

			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_EQUAL, 1));
		}

		case '+':
		{
			if ('+' == buf_reader_peek_n(scanner->reader, 1))
			{
				CONSUME_TOKEN(scanner_consume_operator(
					scanner,
					TOK_PLUS_PLUS,
					2
				));
			}

			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_PLUS, 1));
		}

		case '-':
		{
			if ('-' == buf_reader_peek_n(scanner->reader, 1))
			{
				CONSUME_TOKEN(scanner_consume_operator(
					scanner,
					TOK_MINUS_MINUS,
					2
				));
			}

			if (
				char_is_digit(buf_reader_peek_n(scanner->reader, 1))
				|| (
					'.' == buf_reader_peek_n(scanner->reader, 1)
					&& char_is_digit(buf_reader_peek_n(scanner->reader, 2))
				)
			)
			{
				CONSUME_TOKEN(scanner_consume_number(scanner));
			}

			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_MINUS, 1));
		}

		case '*':
		{
			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_STAR, 1));
		}

		case '^':
		{
			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_CARET, 1));
		}

		case '/':
		{
			if (
				'*' == buf_reader_peek_n(scanner->reader, 1)
				|| '\\' == buf_reader_peek_n(scanner->reader, 1)
			)
			{
				scanner_skip_whitespace(scanner);
				return scanner_read_next(scanner);
			}

			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_SLASH_FWD, 1));
		}

		case '%':
		{
			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_PERCENT, 1));
		}

		case '>':
		{
			if ('=' == buf_reader_peek_n(scanner->reader, 1))
			{
				CONSUME_TOKEN(scanner_consume_operator(
					scanner,
					TOK_GT_EQUAL,
					2
				));
			}

			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_GREATER_THAN, 1));
		}

		case '<':
		{
			if ('=' == buf_reader_peek_n(scanner->reader, 1))
			{
				CONSUME_TOKEN(scanner_consume_operator(
					scanner,
					TOK_LT_EQUAL,
					2
				));
			}

			CONSUME_TOKEN(scanner_consume_operator(scanner, TOK_LESS_THAN, 1));
		}

		case '!':
		{
			if ('=' == buf_reader_peek_n(scanner->reader, 1))
			{
				CONSUME_TOKEN(scanner_consume_operator(
					scanner,
					TOK_EXCLAM_EQUAL,
					2
				));
			}

			break;
		}

		DEFAULT_BREAK
	}

	UNEXPECTED_CHARACTER_MSG(msg, nextChar)

	CONSUME_TOKEN(token_new_error(
		scanner->reader->lineNumber,
		scanner->reader->columnNumber,
		msg
	));

#undef CONSUME_TOKEN
}

void scanner_read_all(scanner_t* scanner)
{
	const token_t* lastToken = scanner_read_next(scanner);

	while (
		NULL != lastToken
		&& TOK_ERROR != lastToken->type
		&& TOK_EOS != lastToken->type
	)
	{
		lastToken = scanner_read_next(scanner);
	}
}